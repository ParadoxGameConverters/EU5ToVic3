#ifndef CULTURE_MAPPER_H
#define CULTURE_MAPPER_H
#include "ColonialRegionMapper/ColonialRegionMapper.h"
#include "CultureDefinitionLoader/CultureDef.h"
#include "CultureMappingRule.h"
#include "Helpers/LocKeyRegistry.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include "TraitDefinitionLoader/TraitDef.h"
#include "WesternizationMapper/WesternizationMapper.h"
#include <filesystem>

/* CultureMapper turns EU5 cultures into Vic3 cultures.
 *
 * The rules in culture_map.txt go first, first match wins. Whatever no rule catches passes through under its own EU5 name, and
 * gets a Vic3 definition generated for it: heritage, language and traditions from the culture_trait_*_map.txt files, names from
 * the EU5 language (or dialect) it speaks unless name_list_map.txt says otherwise, last names from a related Vic3 culture if that
 * language has none, color from EU5 and localization from EU5.
 *
 * Newcomers in a colonial region turn into neocultures, unless a regional rule already knows what to do with them (castilians in
 * Mexico are mexicans). A newcomer is anyone none of whose culture groups was living in that Vic3 superregion when the EU5 world was made
 * (in_game/map_data/location_templates.txt). Neocultures go by the tightest culture group (neo-<colony>-<group>), so serbians and
 * croatians in New England become one South Slavic-American people, and turkmens in Brazil Turkic-Brazilians.
 */

namespace EU5
{
class CultureLoader;
class LanguageParser;
class ReligionLoader;
class EU5LocalizationLoader;
} // namespace EU5

namespace V3
{
class ClayManager;
}
namespace mappers
{
class NameListLoader;
class NameListEntry;
class NameListMapper;
class NameListMapping;
class CultureTraitMapping;
class CultureTraitMapper;
class ProvinceMapper;
class CultureMapper: commonItems::parser
{
  public:
	CultureMapper() = default;

	void loadMappingRules(std::istream& theStream);
	void loadMappingRules(const std::filesystem::path& fileName);
	void loadColonialRules(std::istream& theStream);
	void loadColonialRules(const std::filesystem::path& fileName);
	void loadWesternizationRules(std::istream& theStream);
	void loadWesternizationRules(const std::filesystem::path& fileName);
	void expandCulturalMappings(const V3::ClayManager& clayManager, const EU5::CultureLoader& cultureLoader, const EU5::ReligionLoader& religionLoader);

	[[nodiscard]] const auto& getMacros() const { return encounteredMacros; }
	[[nodiscard]] const auto& getUnMappedCultures() const { return unmappedCultures; }
	[[nodiscard]] const auto& getUsedCultures() const { return usedCultures; }
	[[nodiscard]] const auto& getCultureRecord() const { return eu5ToVic3CultureRecord; } // EU5 culture -> every Vic3 culture it became.
	[[nodiscard]] const auto& getV3CultureDefinitions() const { return v3CultureDefinitions; }
	void setV3CultureDefinitions(const std::map<std::string, CultureDef>& culDefs) { v3CultureDefinitions = culDefs; }
	[[nodiscard]] const auto& getColonialRegionMapper() const { return colonialRegionMapper; }

	[[nodiscard]] std::optional<std::string> cultureMatch(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& eu5culture,
		 const std::string& eu5religion,
		 const std::string& v3state,
		 const std::string& v3ownerTag,
		 bool neoCultureRequest = false,
		 bool silent = false);

	// This is a check where we ping for a v3 culture without having a clue what we're asking for exactly.
	// 1. If the state is colonial, and we have a record of that eu5 culture having a neoculture in that colony,
	//	then we return that neoculture.
	// 2. If the state is colonial, and we don't have a record of eu5 culture having a neoculture in that colony,
	//	it's possible we're a native country, and return regular match.
	// 3. If the state is not colonial, return regular match same as 2.
	[[nodiscard]] std::optional<std::string> suspiciousCultureMatch(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& eu5culture,
		 const std::string& eu5religion,
		 const std::string& v3state,
		 const std::string& v3ownerTag);

	// Files every native culture group under the Vic3 superregion its home location ends up in. Needs expandCulturalMappings first.
	void catalogueNativeCultures(const EU5::CultureLoader& cultureLoader, const ProvinceMapper& provinceMapper, const V3::ClayManager& clayManager);

	// Should people of this culture living in this state be asked for a neoculture? Only newcomers in colonial regions qualify.
	[[nodiscard]] bool isNeoCultureCandidate(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const std::string& eu5culture,
		 const std::string& v3state) const;

	[[nodiscard]] bool isNeoCulture(const std::string& v3Culture) const { return neoCultureParents.contains(v3Culture); }

	// Tells us how many people of an EU5 culture joined a neoculture. The most numerous ones become its parent culture.
	void countNeoCulturePeople(const std::string& eu5Culture, const std::string& v3Culture, double size);

	void generateCultureDefinitions(const std::filesystem::path& nameListsPath,
		 const std::filesystem::path& nameListMapPath,
		 const std::filesystem::path& cultureHeritagesPath,
		 const std::filesystem::path& cultureLanguagesPath,
		 const std::filesystem::path& cultureTraditionsPath,
		 const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const EU5::EU5LocalizationLoader& eu5Locs);

	void loadCultureDefinitions(const commonItems::ModFilesystem& modFS);
	void setLocKeyRegistry(const std::shared_ptr<helpers::LocKeyRegistry>& registry) { locKeys = registry; }
	void loadTraitDefinitions(const commonItems::ModFilesystem& modFS);

	void injectReligionsIntoCultureDefs(const V3::ClayManager& clayManager);

	[[nodiscard]] int getWesternizationScoreForCulture(const std::string& cultureName) const;
	[[nodiscard]] int getLiteracyScoreForCulture(const std::string& cultureName) const;
	[[nodiscard]] int getIndustryScoreForCulture(const std::string& cultureName) const;

	[[nodiscard]] bool isCultureInHeritageGroup(const std::string& culture, const std::string& heritageGroup) const;
	[[nodiscard]] std::optional<bool> doCulturesShareHeritage(const std::string& cultureA, const std::string& cultureB) const;
	[[nodiscard]] std::optional<bool> doCulturesShareLanguage(const std::string& cultureA, const std::string& cultureB) const;
	[[nodiscard]] std::optional<bool> doCulturesShareTradition(const std::string& cultureA, const std::string& cultureB) const;

	[[nodiscard]] bool isCultureNeoCulturallyOverridden(const std::string& culture) const;

  private:
	void pickNeoCultureParents();
	void claimNameKeys(); // EU5 names get keys that leave the game's texts alone
	[[nodiscard]] std::optional<std::string> findRelatedGameCulture(const std::string& v3CultureName,
		 const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader) const;
	[[nodiscard]] static std::string resolveReferences(const std::string& text, const EU5::EU5LocalizationLoader& eu5Locs);
	static void copyNamePoolNames(CultureDef& cultureDef, const NameListEntry& namePool);
	[[nodiscard]] static std::string localizeName(const std::string& name,
		 const std::vector<std::string>& qualifiers,
		 const EU5::EU5LocalizationLoader& eu5Locs);
	[[nodiscard]] static std::string localizeNamePart(const std::string& part,
		 const std::vector<std::string>& qualifiers,
		 const EU5::EU5LocalizationLoader& eu5Locs);
	[[nodiscard]] static std::string localizeNameKey(const std::string& key,
		 const std::vector<std::string>& qualifiers,
		 const EU5::EU5LocalizationLoader& eu5Locs);
	static void addEU5Names(CultureDef& cultureDef,
		 const std::vector<std::string>& names,
		 const std::vector<std::string>& qualifiers,
		 const EU5::EU5LocalizationLoader& eu5Locs,
		 std::set<std::string>& commonTarget,
		 std::set<std::string>& regalTarget);
	[[nodiscard]] static bool copyEU5Names(CultureDef& cultureDef,
		 const std::string& eu5CultureName,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::EU5LocalizationLoader& eu5Locs);
	[[nodiscard]] static EU5::LanguageParser findDialectParser(const EU5::LanguageParser& languageParser, const std::optional<std::string>& dialect);
	[[nodiscard]] static std::vector<std::string> dialectFirst(const std::vector<std::string>& dialectNames, const std::vector<std::string>& languageNames);
	static void importLocalizationForNeoCulture(CultureDef& newDef, const ColonialRegionMapping& colony, int colonialCulturesCount);
	[[nodiscard]] static commonItems::Color generateCultureColor(const std::string& cultureName);
	[[nodiscard]] std::string getClosestCultureGroup(const std::string& eu5culture) const;
	[[nodiscard]] std::string getNeoCultureMatch(const std::string& eu5culture, const std::string& v3state, const V3::ClayManager& clayManager);
	// What generated definitions had to go without. Each case is a debug line, each count one warning at the end.
	struct DefinitionGaps
	{
		int traitless = 0;
		int languageless = 0;
		int brokenNamePools = 0;
		int nameless = 0;
		int surnameless = 0;
		int unlocalized = 0;
		int unknown = 0; // in use, but EU5 doesn't know them
	};
	[[nodiscard]] static CultureDef generateCultureDefinition(const std::string& eu5CultureName,
		 const CultureTraitMapper& cultureTraitMapper,
		 const NameListMapper& nameListMapper,
		 const NameListLoader& nameListLoader,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::EU5LocalizationLoader& eu5Locs,
		 DefinitionGaps& gaps);
	// Not every EU5 language has last names. Cultures without them share those of the Vic3 culture they're linked to in culture_map.txt.
	// Those linked to nobody use their first names again: Vic3 leaves most people without a first name too if their culture has no last names.
	void borrowMissingLastNames(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 DefinitionGaps& gaps);
	static void applyTraits(CultureDef& newDef, const CultureTraitMapping& traits, const std::string& eu5Language, DefinitionGaps& gaps);
	[[nodiscard]] static bool copyNameListNames(CultureDef& newDef,
		 const NameListMapping& nameListMatch,
		 const NameListLoader& nameListLoader,
		 DefinitionGaps& gaps);
	[[nodiscard]] static commonItems::Color pickCultureColor(const std::string& eu5CultureName, const EU5::CultureLoader& cultureLoader);
	[[nodiscard]] std::optional<CultureDef> generateNeoCultureDefinition(const std::string& neoCultureName,
		 const CultureTraitMapper& cultureTraitMapper,
		 const NameListMapper& nameListMapper,
		 const NameListLoader& nameListLoader,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::EU5LocalizationLoader& eu5Locs,
		 DefinitionGaps& gaps) const;
	void reportDefinitionGaps(const DefinitionGaps& gaps) const; // one warning per kind, westernization links included

	void recordCultureMapping(const std::string& eu5Culture, const std::string& v3Culture);
	void markNeoCultureOverrides();

	void registerKeys();

	std::vector<CultureMappingRule> cultureMapRules;
	std::map<std::string, std::string> encounteredMacros;
	std::set<std::string> unmappedCultures; // same name for eu5 as for vic3.
	std::set<std::string> usedCultures;		 // Only the stuff we actually use in Vic3.
	std::map<std::string, CultureDef> v3CultureDefinitions;
	std::map<std::string, TraitDef> v3TraitDefinitions;
	std::map<std::string, std::map<std::string, std::string>> colonyNeoCultureTargets; // colony->[eu5 culture -> v3 neoculture]
	std::map<std::string, std::pair<std::string, std::string>> neoCultureParents;		  // v3 neoculture -> [eu5 culture group, parent eu5 culture]
	std::map<std::string, std::map<std::string, double>> neoCulturePeople;				  // v3 neoculture -> [eu5 culture -> how many of them joined]
	std::map<std::string, std::string> eu5CultureToClosestGroup;							  // serbian->south_slavic_group
	std::map<std::string, std::set<std::string>> superRegionNativeGroups; // v3 superregion -> eu5 cultures and all their groups living there at start
	std::map<std::string, std::set<std::string>> eu5ToVic3CultureRecord;	 // recording all targets a particular eu5 culture mapped to.
	std::set<std::string> eu5OverriddenNeoCultures;								 // Stuff like a modded brazilian or american - these must not generate neocultures
	std::set<std::string> eu5OverriddenNeoCultureGroups;						 // Same thing for whole culture groups.
	std::map<std::string, std::vector<std::string>> eu5CultureToGroups;	 // castilian->{iberian_group ...}. EU5 cultures can have several.

	ColonialRegionMapper colonialRegionMapper;
	WesternizationMapper westernizationMapper;

	std::shared_ptr<helpers::LocKeyRegistry> locKeys;
};
} // namespace mappers

#endif // CULTURE_MAPPER_H
