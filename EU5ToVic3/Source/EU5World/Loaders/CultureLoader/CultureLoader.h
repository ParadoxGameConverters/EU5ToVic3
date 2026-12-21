#ifndef EU5_CULTURE_LOADER_H
#define EU5_CULTURE_LOADER_H
#include "CultureParser.h"
#include "LanguageParser.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <memory>
#include <vector>

/* EU5 cultures are flat. A culture belongs to any number of culture groups (and groups are little more than names with modifiers),
 * and speaks a language or a dialect of one. Languages belong to language families. These are four separate databases in
 * in_game/common/{cultures, culture_groups, languages, language_families}, and we load them all here.
 */

namespace EU5
{
class SaveCulture;
class CultureLoader: commonItems::parser
{
  public:
	CultureLoader() = default;

	void loadCultures(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory);

	// These are for testing, or for piecemeal loading. They don't cross-verify anything.
	void loadCultures(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void loadCultureGroups(std::istream& theStream);
	void loadLanguages(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void loadLanguageFamilies(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	// Cultures that exist only in the save: merged ones (italian_group, german_group) and leftovers of removed mods. They become regular
	// cultures here, so that the mappers can map them by group and language like any other. Ones we already know are left alone.
	void injectSaveCultures(const std::map<int, std::shared_ptr<SaveCulture>>& saveCultures);

	// in_game/map_data/location_templates.txt says who lived where when the world was made. Those are the natives, everyone else came later.
	void loadNativeCultures(const commonItems::ModFilesystem& modFS);
	void loadNativeCultures(std::istream& theStream);
	[[nodiscard]] const auto& getLocationNativeCultures() const { return locationNativeCultures; } // location -> culture

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] const auto& getCultureGroupNames() const { return cultureGroupNames; }
	[[nodiscard]] const auto& getLanguages() const { return languages; }
	[[nodiscard]] const auto& getLanguageFamilyColors() const { return languageFamilyColors; }

	[[nodiscard]] bool containsCulture(const std::string& culture) const { return cultures.contains(culture); }
	[[nodiscard]] bool containsCultureGroup(const std::string& cultureGroup) const { return cultureGroupNames.contains(cultureGroup); }
	[[nodiscard]] bool containsLanguage(const std::string& language) const { return languages.contains(language); }
	[[nodiscard]] bool containsDialect(const std::string& dialect) const { return dialectLanguages.contains(dialect); }

	[[nodiscard]] std::optional<std::vector<std::string>> getCultureGroups(const std::string& culture) const;
	[[nodiscard]] std::set<std::string> getCulturesInGroup(const std::string& cultureGroup) const;
	// The tightest group a culture belongs to: south_slavic_group rather than slavic_group. A culture without groups is its own group.
	[[nodiscard]] std::string getClosestCultureGroup(const std::string& culture) const;
	[[nodiscard]] std::optional<std::string> getLanguage(const std::string& culture) const; // Always a language, never a dialect.
	[[nodiscard]] std::optional<std::string> getDialect(const std::string& culture) const;	 // Only if the culture speaks a dialect.
	[[nodiscard]] std::optional<std::string> getLanguageForDialect(const std::string& dialect) const;
	[[nodiscard]] std::optional<std::string> getLanguageFamily(const std::string& language) const;
	[[nodiscard]] std::optional<commonItems::Color> getColor(const std::string& culture) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void clearAllRegisteredKeywords();
	void verifyCultures();
	void verifyCultureGroups(const std::string& cultureName, CultureParser& culture) const;
	void verifyCultureLanguage(const std::string& cultureName, const CultureParser& culture) const;
	void verifyCultureColor(const std::string& cultureName, CultureParser& culture) const;
	// Puts the culture group the save culture merged ahead of the others. False if we don't know that group.
	[[nodiscard]] bool putMergedCultureGroupFirst(CultureParser& culture, const SaveCulture& saveCulture) const;

	parser cultureGroupsParser;
	parser languagesParser;
	parser languageFamiliesParser;
	parser nativesParser;

	std::map<std::string, CultureParser> cultures;
	std::set<std::string> cultureGroupNames;
	std::map<std::string, LanguageParser> languages;
	std::map<std::string, std::string> dialectLanguages;									 // dialect -> language
	std::map<std::string, std::optional<commonItems::Color>> languageFamilyColors; // family -> color, if any
	std::map<std::string, std::string> locationNativeCultures;							 // location -> culture living there at game start
};
} // namespace EU5

#endif // EU5_CULTURE_LOADER_H
