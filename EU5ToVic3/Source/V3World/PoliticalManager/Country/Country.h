#ifndef V3_COUNTRY_H
#define V3_COUNTRY_H
#include "Character.h"
#include "Color.h"
#include "Configuration.h"
#include "Date.h"
#include "EconomyManager/NationalBudget/Sector.h"
#include "FlagCrafter/FlagCrafter.h"
#include "IGIdeologiesMapper/IGIdeologiesMapping.h"
#include "IdeaEffectsMapper/IdeaEffectsMapper.h"
#include "Loaders/TechLoader/Tech.h"
#include "Parser.h"
#include "PoliticalManager/Diplomacy/Relation.h"
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

extern commonItems::Color::Factory laFabricaDeColor;

/* V3 Country: vanilla definitions, the source country, substates, pop counts, conversion from EU5 (color, names,
 * capital, cultures, religion, tier), westernization, literacy, wealth and techs, and the V3-side tech/law queries substates use for
 * infrastructure and buildings, and the economy's sectors, budgets and bureaucracy.
 */

namespace EU5
{
class Country;
class CultureLoader;
class ReligionLoader;
class EU5LocalizationLoader;
} // namespace EU5
namespace mappers
{
class CharacterTraitMapper;
class CountryTierMapper;
class CultureMapper;
class ReligionMapper;
class PopulationSetupMapper;
class TechSetupMapper;
} // namespace mappers
namespace V3
{
class ClayManager;
class LocalizationLoader;
class Building;
class SubState;
class Vic3DefinesLoader;
class PoliticalDefinesLoader;
struct Law;
struct VanillaCommonCountryData
{
	std::string type;
	std::string vanillaType;
	std::string vanillaTier;
	std::string tier;
	std::set<std::string> cultures;
	std::string religion;
	std::string capitalStateName;
	std::optional<commonItems::Color> color;
	std::optional<commonItems::Color> primaryUnitColor;
	std::optional<commonItems::Color> secondaryUnitColor;
	std::optional<commonItems::Color> tertiaryUnitColor;
	bool is_named_from_capital = false;
};

struct UnprocessedData
{
	std::vector<std::string> vanillaHistoryElements;
	std::vector<std::string> vanillaPopulationElements;
	std::vector<std::string> vanillaCharacterElements;
	std::vector<std::string> vanillaDiplomaticPlayElements;
};

struct ProcessedData
{
	enum class DISCRIMINATION_LEVEL
	{
		Ethnostate = 1,
		National_Supremacy = 2,
		Racial_Segregation = 3,
		Cultural_Exclusion = 4,
		Multicultural = 5,
		Unknown = 6
	};

	std::string type;
	std::string tier;
	std::set<std::string> cultures;
	std::string religion;
	std::string capitalStateName;
	std::optional<commonItems::Color> color;
	std::optional<commonItems::Color> primaryUnitColor;
	std::optional<commonItems::Color> secondaryUnitColor;
	std::optional<commonItems::Color> tertiaryUnitColor;
	bool is_named_from_capital = false;
	std::set<std::string> effects;
	std::string literacyEffect; // effect_starting_pop_literacy_...
	std::string wealthEffect;	 // effect_starting_pop_wealth_...
	std::set<std::string> laws;
	std::map<std::string, int> institutions;
	std::string socialHierarchy; // british_indian_caste_system, edo_system, or nothing for vanilla's default.
	bool wasGP = false;
	double literacy = 0;
	double civLevel = 0;
	bool westernized = false;
	double industryFactor = 1.0; // Modifier changed if EuroCentrism enabled
	double industryWeight = 0;	  // share of global industry a country should get, not normalized
	int CPBudget = 0;				  // Construction Points for a country to spend on it's development
	std::map<std::string, std::shared_ptr<Sector>> industrySectors;
	double productionTechPercentile = 0;
	double perCapitaDev = 0;
	double landlessShare = 0;	  // share of its people the country has no land for.
	double treasuryHeadroom = 0; // GBP a week of projected income not yet spoken for by government-funded buildings.
	double treasuryYears = 0;	  // EU5 gold less loans, in years of EU5 income. Vic3 adds that many years of its own income to the treasury.
	double prestige = 0;			  // Vic3 prestige inherited from EU5, fading away.
	mappers::IdeaEffect ideaEffect;
	std::map<std::string, mappers::IGIdeologyMod> igIdeologyModifiers;
	std::set<std::string> techs;
	std::vector<Character> characters;
	std::map<std::string, Relation> relations; // filled by diplomacy.
	std::string overlordTag;						 // filled by diplomacy.
	std::set<std::string> rivals;					 // filled by diplomacy.
	std::map<std::string, int> truces;			 // filled by diplomacy: target, months left.
	bool isHREmember = false;						 // the emperor too.
	bool oldWorld = true;							 // capital in geographic_region_old_world, and no colony. Some laws want it.
	bool frontier = false;							 // borders decentralized lands, as frontier colonization wants.
	bool isHREmperor = false;
	std::vector<std::string> vanillaHistoryElements;		  // stanzas from vanilla country histories, ready for direct dump.
	std::vector<std::string> vanillaPopulationElements;	  // stanzas from vanilla population histories, ready for direct dump.
	std::vector<std::string> vanillaCharacterElements;		  // stanzas from vanilla character histories, ready for direct dump.
	std::vector<std::string> vanillaDiplomaticPlayElements; // stanzas from vanilla diplomatic play histories, ready for direct dump.

	std::string name;
	std::string adjective;
	std::map<std::string, std::string> namesByLanguage;		// language, name
	std::map<std::string, std::string> adjectivesByLanguage; // language, adj

	std::map<std::string, int> admStrategies;
	std::map<std::string, int> dipStrategies;
	std::map<std::string, int> polStrategies;
	std::map<std::string, std::string> targetSecretGoals;

	DISCRIMINATION_LEVEL discriminationLevel = DISCRIMINATION_LEVEL::Unknown;

	std::map<FlagCrafter::FLAGTYPE, std::string> flags; // flag type -> coat of arms key. Empty for those keeping their vanilla flags.
};

class Country: commonItems::parser
{
  public:
	Country() = default;
	void initializeCountry(std::istream& theStream);
	void storeVanillaCountryType(std::istream& theStream);
	void setTag(const std::string& theTag) { tag = theTag; }
	void setSourceCountry(const std::shared_ptr<EU5::Country>& theCountry) { sourceCountry = theCountry; }
	void setReligion(const std::string& religion) { processedData.religion = religion; }
	void addCulture(const std::string& culture) { processedData.cultures.emplace(culture); }
	void findCapitalAmongHomelands(const ClayManager& clayManager);  // once homelands are known
	void electRuler(const PoliticalDefinesLoader& politicalDefines); // once characters and laws are known

	void convertFromEU5Country(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const mappers::IdeaEffectsMapper& ideaEffectMapper,
		 const mappers::CountryTierMapper& countryTierMapper,
		 bool downTiers = false);
	// What converting from EU5 had to make up. Each gap is a debug line, PoliticalManager adds them up into one warning each.
	struct ConversionGaps
	{
		bool colorless = false;
		bool nameless = false;
		bool religionFallback = false; // EU5 religion missing or unmapped, borrowed one from pops or vanilla
		bool religionless = false;
		bool cultureFallback = false; // EU5 primary culture missing or unmapped, borrowed one from pops or vanilla
		bool cultureless = false;
	};
	[[nodiscard]] const auto& getConversionGaps() const { return conversionGaps; }
	void determineWesternizationWealthAndLiteracy(double topTech,
		 double topInstitutions,
		 const mappers::CultureMapper& cultureMapper,
		 Configuration::EUROCENTRISM eurocentrism,
		 const mappers::PopulationSetupMapper& populationSetupMapper,
		 double worldDevelopment);
	void setTechs(const mappers::TechSetupMapper& techSetupMapper, double productionScore, double militaryScore, double societyScore);
	[[nodiscard]] double getTotalTechs() const;
	void convertCharacters(const mappers::CharacterTraitMapper& characterTraitMapper,
		 float ageShift,
		 const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const EU5::EU5LocalizationLoader& eu5LocLoader,
		 const date& conversionDate); // EU5 advances in EU4-sized techs, plus whatever idea effects add. 0 without a source.
	void copyVanillaData(const LocalizationLoader& v3LocLoader);
	void generateDecentralizedData(const LocalizationLoader& v3LocLoader, const EU5::EU5LocalizationLoader& eu5LocLoader);
	// A landless nation for a culture nobody else speaks for. A dead EU5 country of that culture lends it name, color and rank, if there is
	// one; otherwise it goes by the fallbacks. Cultures, type, capital and religion are the caller's to set.
	void generateSecessionNationData(const std::shared_ptr<EU5::Country>& deadNation,
		 const mappers::CountryTierMapper& countryTierMapper,
		 int stateCount,
		 const std::string& fallbackName,
		 const std::string& fallbackAdjective,
		 const std::optional<commonItems::Color>& fallbackColor);

	// Decentralized World turns some vanilla nations (SWE, FRA, HUN...) into decentralized placeholders with DW capitals and cultures.
	// An EU5 country landing on such a tag must not inherit any of that.
	[[nodiscard]] bool isVanillaForcedDecentralized() const;
	[[nodiscard]] std::map<std::string, double> getCensus() const; // culture -> people, from substate demographics before pops exist.

	[[nodiscard]] const auto& getTag() const { return tag; }
	[[nodiscard]] const auto& getVanillaData() const { return vanillaData; }
	[[nodiscard]] const auto& getProcessedData() const { return processedData; }
	[[nodiscard]] const auto& getIndustryFactor() const { return processedData.industryFactor; }
	[[nodiscard]] const auto& getIndustryWeight() const { return processedData.industryWeight; }
	[[nodiscard]] const auto& getCPBudget() const { return processedData.CPBudget; }
	void setIndustryWeight(const double theIndustryWeight) { processedData.industryWeight = theIndustryWeight; }
	void setLandlessShare(const double theShare) { processedData.landlessShare = theShare; }
	void setCPBudget(const int theBudget) { processedData.CPBudget = theBudget; }
	void setProductionTechPercentile(const double productionScore) { processedData.productionTechPercentile = productionScore; }
	void setPerCapitaDev(const double pDev) { processedData.perCapitaDev = pDev; }
	void setTreasuryYears(const double theYears) { processedData.treasuryYears = theYears; }
	void setPrestige(const double thePrestige) { processedData.prestige = thePrestige; }
	void setTreasuryHeadroom(const double theHeadroom) { processedData.treasuryHeadroom = theHeadroom; }
	void spendTreasury(const double theUpkeep) { processedData.treasuryHeadroom -= theUpkeep; }
	[[nodiscard]] const auto& getTreasuryHeadroom() const { return processedData.treasuryHeadroom; }
	void addSector(const std::string& sectorName, const std::shared_ptr<Sector>& sector) { processedData.industrySectors.emplace(sectorName, sector); }
	[[nodiscard]] const auto& getSourceCountry() const { return sourceCountry; }
	[[nodiscard]] const auto& getSubStates() const { return subStates; }
	[[nodiscard]] const auto& getUnownedCoreSubStates() const { return unownedCoreSubStates; }
	[[nodiscard]] const auto& getUnownedProvinces() const { return unownedProvinces; }
	void addSubState(const std::shared_ptr<SubState>& theSubState) { subStates.push_back(theSubState); }
	void addUnownedCoreSubState(const std::shared_ptr<SubState>& theSubState) { unownedCoreSubStates.push_back(theSubState); }
	void addUnownedProvinces(const std::set<std::string>& theProvinces) { unownedProvinces.insert(theProvinces.begin(), theProvinces.end()); }
	void setSubStates(const std::vector<std::shared_ptr<SubState>>& theSubStates) { subStates = theSubStates; }
	void setProcessedData(const ProcessedData& data) { processedData = data; }

	[[nodiscard]] std::string getName(const std::string& language) const;
	[[nodiscard]] std::string getAdjective(const std::string& language) const;
	[[nodiscard]] double getTotalDev() const;
	[[nodiscard]] int getPopCount() const;
	[[nodiscard]] int getVanillaPopCount() const; // vanilla pop count of all the provinces this country holds
	[[nodiscard]] int getIncorporatedPopCount() const;
	[[nodiscard]] static int getPopCount(const std::vector<std::shared_ptr<SubState>>& theSubStates);
	[[nodiscard]] std::map<std::string, double> getCultureBreakdown() const;
	[[nodiscard]] std::map<std::string, double> getJobBreakdown() const;
	[[nodiscard]] std::vector<std::shared_ptr<SubState>> topPercentileStatesByPop(double percentile) const;

	void addTech(const std::string& tech) { processedData.techs.emplace(tech); }
	void addLaw(const auto& lawName) { processedData.laws.emplace(lawName); }
	void removeLaw(const auto& lawName) { processedData.laws.erase(lawName); }
	void addInstitution(const std::string& institution, const int level) { processedData.institutions[institution] = level; }
	void setIGIdeologyModifiers(const std::map<std::string, mappers::IGIdeologyMod>& mods) { processedData.igIdeologyModifiers = mods; }
	void setAdmStrategies(const std::map<std::string, int>& strategies) { processedData.admStrategies = strategies; }
	void setDipStrategies(const std::map<std::string, int>& strategies) { processedData.dipStrategies = strategies; }
	void setPolStrategies(const std::map<std::string, int>& strategies) { processedData.polStrategies = strategies; }
	void addGoal(const std::string& target, const std::string& goal) { processedData.targetSecretGoals.emplace(target, goal); }
	void setDiscriminationLevel(const ProcessedData::DISCRIMINATION_LEVEL level) { processedData.discriminationLevel = level; }
	void setOldWorld(const bool oldWorld) { processedData.oldWorld = oldWorld; }
	void setFrontier(const bool frontier) { processedData.frontier = frontier; }

	[[nodiscard]] Relation& getRelation(const std::string& target);
	[[nodiscard]] const auto& getRelations() const { return processedData.relations; }
	void setRivals(const std::set<std::string>& theRivals) { processedData.rivals = theRivals; }
	[[nodiscard]] const auto& getRivals() const { return processedData.rivals; }
	void addTruce(const std::string& target, int months) { processedData.truces.emplace(target, months); }
	[[nodiscard]] const auto& getTruces() const { return processedData.truces; }
	void setOverlord(const std::string& overlordTag) { processedData.overlordTag = overlordTag; }
	[[nodiscard]] const auto& getOverlord() const { return processedData.overlordTag; }
	void setDeleteRulerFlag() { deleteRuler = true; }

	void setFlags(const std::map<FlagCrafter::FLAGTYPE, std::string>& flags) { processedData.flags = flags; }
	void addFlag(const FlagCrafter::FLAGTYPE flagType, const std::string& flag) { processedData.flags.emplace(flagType, flag); }
	[[nodiscard]] const auto& getFlags() const { return processedData.flags; }
	[[nodiscard]] auto isRulerDeleted() const { return deleteRuler; }
	void leaveIsolationism();
	void determineSocialHierarchy(const mappers::CultureMapper& cultureMapper);
	[[nodiscard]] bool isCoastal() const;
	[[nodiscard]] bool isCultureDiscriminated(const std::string& culture, const mappers::CultureMapper& cultureMapper) const;
	[[nodiscard]] bool hasLaw(const auto& lawName) const { return processedData.laws.contains(lawName); }
	void setVanillaHistoryElements(const std::vector<std::string>& elements) { unprocessedData.vanillaHistoryElements = elements; }
	void setVanillaPopulationElements(const std::vector<std::string>& elements) { unprocessedData.vanillaPopulationElements = elements; }
	void setVanillaCharacterElements(const std::vector<std::string>& elements) { unprocessedData.vanillaCharacterElements = elements; }
	void setVanillaDiplomaticPlayElements(const std::vector<std::string>& elements) { unprocessedData.vanillaDiplomaticPlayElements = elements; }

	[[nodiscard]] int getTechInfraCap(const std::map<std::string, Tech>& techMap) const;
	[[nodiscard]] double getTechInfraMult(const std::map<std::string, Tech>& techMap) const;
	[[nodiscard]] int getThroughputMax(const std::map<std::string, Tech>& techMap) const;
	[[nodiscard]] bool hasAnyOfTech(const std::set<std::string>& techs) const;
	[[nodiscard]] bool hasAnyOfLawUnlocking(const std::set<std::string>& laws) const;
	[[nodiscard]] bool hasAnyOfLawBlocking(const std::set<std::string>& laws) const;
	[[nodiscard]] int getGovBuildingMax(const std::string& building,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap) const;

	[[nodiscard]] bool isCountryDynamic() const { return dynamicCountry; }

	[[nodiscard]] double calculateBureaucracyUsage(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const;
	[[nodiscard]] double calculateBureaucracyTarget(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const;
	// Hands out government administrations generating at most target bureaucracy, never employing more people than a substate has to spare.
	void distributeGovAdmins(double target, int PMGeneration, const std::map<std::string, Tech>& techMap, const Building& blueprint) const;

  private:
	[[nodiscard]] static commonItems::Color generateDecentralizedColors(const std::string& tag);
	void registerKeys();
	void loadVanillaColor(std::istream& theStream, std::optional<commonItems::Color>& target, const std::string& colorName) const;
	void registerVanillaTypeKeys();

	void generateDecentralizedLocs(const LocalizationLoader& v3LocLoader, const EU5::EU5LocalizationLoader& eu5LocLoader);
	void setDecentralizedEffects();

	void convertColors();
	void adoptVanillaColors();
	void convertLocalizations(const EU5::Country& eu5Country);
	static void sanitize(std::string& text);
	void convertCapital(const ClayManager& clayManager);
	[[nodiscard]] bool ownsState(const std::string& stateName) const;
	void convertReligion(const mappers::ReligionMapper& religionMapper);
	void convertCulture(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader);
	void convertPrimaryCulture(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader);
	void addCensusCultures(const std::map<std::string, double>& census);
	[[nodiscard]] bool isVanillaEmpire() const;
	void convertTier(const mappers::CountryTierMapper& countryTierMapper, bool downTiers);
	[[nodiscard]] std::optional<int> countProvinces() const;
	void calculateBaseLiteracy();
	void calculateWesternization(double topTech, double topInstitutions, const mappers::CultureMapper& cultureMapper, Configuration::EUROCENTRISM eurocentrism);
	void adjustLiteracy(const mappers::CultureMapper& cultureMapper, Configuration::EUROCENTRISM eurocentrism);
	void applyLiteracyAndWealthEffects(const mappers::PopulationSetupMapper& populationSetupMapper, double worldDevelopment);
	void determineCountryType();
	[[nodiscard]] double calcSubStateBureaucracy(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const;
	[[nodiscard]] double calcInstitutionBureaucracy(const Vic3DefinesLoader& defines) const;
	[[nodiscard]] double calcCharacterBureaucracy() const;
	static void distributeGovAdminRemainders(double target,
		 int PMGeneration,
		 const std::vector<std::shared_ptr<SubState>>& topSubstates,
		 const Building& blueprint,
		 std::map<std::shared_ptr<SubState>, std::shared_ptr<Building>>& govAdmins,
		 double generated);
	[[nodiscard]] std::optional<Tech> getTechFromMap(const std::string& techName, const std::map<std::string, Tech>& techMap) const;

	std::string tag;
	std::optional<VanillaCommonCountryData> vanillaData;
	ProcessedData processedData;
	ConversionGaps conversionGaps;
	UnprocessedData unprocessedData;
	bool dynamicCountry = false;
	bool deleteRuler = false; // Don't convert rulers in PUs due to CTDs.

	std::shared_ptr<EU5::Country> sourceCountry;
	std::vector<std::shared_ptr<SubState>> subStates;
	std::vector<std::shared_ptr<SubState>> unownedCoreSubStates; // substates this country has eu5 cores on but does *not* own.
	std::set<std::string> unownedProvinces; // Derived provinces we want released. Doesn't necessarily match unownedCoreSubStates! We tweak for borders!
};
} // namespace V3

#endif // V3_COUNTRY_H
