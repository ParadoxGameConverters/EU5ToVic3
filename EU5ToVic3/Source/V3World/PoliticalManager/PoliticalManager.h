#ifndef POLITICAL_MANAGER_H
#define POLITICAL_MANAGER_H
#include "AISecretGoalMapper/AISecretGoalMapper.h"
#include "AIStrategyMapper/AIStrategyMapper.h"
#include "CasusBelliMapper/CasusBelliMapper.h"
#include "CharacterTraitMapper/CharacterTraitMapper.h"
#include "ColonialTagMapper/ColonialTagMapper.h"
#include "Configuration.h"
#include "CountryTierMapper/CountryTierMapper.h"
#include "Diplomacy/Agreement.h"
#include "Diplomacy/DiplomaticPlay.h"
#include "Diplomacy/PowerBloc.h"
#include "Diplomacy/Treaty.h"
#include "DiplomaticMapper/DiplomaticMapper.h"
#include "IGIdeologiesMapper/IGIdeologiesMapper.h"
#include "IdeaEffectsMapper/IdeaEffectsMapper.h"
#include "LawMapper/LawMapper.h"
#include "Loaders/DefinesLoader/PoliticalDefinesLoader.h"
#include "Loaders/MajorFormablesLoader/MajorFormablesLoader.h"
#include "Loaders/PowerBlocPrincipleLoader/PowerBlocPrincipleLoader.h"
#include "Loaders/ReleasablesLoader/ReleasablesLoader.h"
#include "Loaders/SubjectTypeLoader/SubjectTypeLoader.h"
#include "Loaders/TreatyArticleLoader/TreatyArticleLoader.h"
#include "Loaders/VanillaCharacterLoader/VanillaCharacterLoader.h"
#include "Loaders/VanillaCountryHistoryLoader/VanillaCountryHistoryLoader.h"
#include "Loaders/VanillaDiplomacyLoader/VanillaDiplomacyLoader.h"
#include "Loaders/VanillaDiplomaticPlayLoader/VanillaDiplomaticPlayLoader.h"
#include "Loaders/VanillaPopulationHistoryLoader/VanillaPopulationHistoryLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "PopulationSetupMapper/PopulationSetupMapper.h"
#include "PowerBlocMapper/PowerBlocMapper.h"
#include "SecessionNationMapper/SecessionNationMapper.h"
#include "TechSetupMapper/TechSetupMapper.h"
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* PoliticalManager: the country container, vanilla countries, EU5 country import, decentralized countries for
 * leftover clay, conversion of all three kinds of countries, westernization, tech, laws, and diplomacy: subjects, treaties, power blocs
 * (the HRE among them), rivals, truces and wars.
 *
 * Releasables are dead countries with cores: they get whole states where they hold most of one, and the faith of their people there.
 *
 * Secession nations: Vic3 lets a culture secede or be released only as a country definition that names it. A culture with a homeland and
 * no such definition but decentralized ones gets a landless nation: all its homeland states, released as a whole, recognized or not by
 * the region of its capital, and the tag and name of the grandest dead EU5 country its people came from, if any.
 *
 * Major formables are fitted to the world: they take in converted cultures of their heritage living on their land, and their territory
 * grows to the states nearby where their cultures are most of the people. The rest of each block goes out as vanilla wrote it.
 *
 * Incorporation, treaty ports and colonial claims: states away from the capital's region are incorporated only if
 * they're someone's homeland the citizenship law accepts, lone port provinces far from home become treaty ports, and colonial nations
 * claim the decentralized land around them.
 *
 * Wars become diplomatic plays gone to war. A country may be in several, as vanilla's Brazil starts in two (00_south_american_wars.txt),
 * but two countries fight each other in one only: the first, by EU5's war IDs. The casus belli picks the play, which must suit who's whose
 * subject (see casus_belli_map.txt), and civil wars are revolutions. Allies on either side come along as backers.
 *
 * Colonial tag replacement: colonial_tags.txt speaks only Vic3 (capital states and colonial regions). EU5 colonial nations come with
 * dynamic tags (AAA56) and are mapped to generated ones (X12), which is what gets replaced.
 */

namespace EU5
{
class Country;
class Agreement;
class War;
class CultureLoader;
class ReligionLoader;
class EU5LocalizationLoader;
} // namespace EU5
namespace mappers
{
class CountryMapper;
class CultureMapper;
class ReligionMapper;
struct CultureDef;
} // namespace mappers
namespace V3
{
struct Demographic;
class Country;
class SubState;
class PopManager;
class ClayManager;
class LocalizationLoader;
class PoliticalManager
{
  public:
	using CulturalSubStates = std::map<std::string, std::vector<std::shared_ptr<SubState>>>; // culture -> substates

	PoliticalManager() = default;

	void initializeVanillaCountries(const commonItems::ModFilesystem& modFS, const commonItems::ModFilesystem& vanillaFS);
	void loadCountryTierMapperRules(const std::filesystem::path& filePath);
	void loadPopulationSetupMapperRules(const std::filesystem::path& filePath);
	void loadIdeaEffectMapperRules(const std::filesystem::path& filePath);
	void loadTechSetupMapperRules(const std::filesystem::path& filePath);
	void loadColonialTagMapperRules(const std::filesystem::path& filePath);
	void loadLawMapperRules(const std::filesystem::path& filePath);
	void loadLawDefinitions(const commonItems::ModFilesystem& modFS);
	void loadIGIdeologiesMapperRules(const std::filesystem::path& filePath);
	void loadAIStrategies(const std::filesystem::path& filePath);
	void loadAISecretGoals(const std::filesystem::path& filePath);
	void loadCharacterTraitMapperRules(const std::filesystem::path& filePath);
	void loadDiplomaticMapperRules(const std::filesystem::path& filePath);
	void loadDiplomaticMapperRules(std::istream& theStream);
	void loadCasusBelliMapperRules(const std::filesystem::path& filePath);
	void loadCasusBelliMapperRules(std::istream& theStream);
	void loadPowerBlocMapperRules(const std::filesystem::path& filePath);
	void loadPowerBlocMapperRules(std::istream& theStream);
	void loadPoliticalDefines(const std::filesystem::path& filePath);
	void loadPoliticalDefines(std::istream& theStream);
	void loadDiplomaticRules(const commonItems::ModFilesystem& modFS); // subject types, treaty articles and bloc principles of the game.
	void loadSubjectTypes(std::istream& theStream);
	void loadTreatyArticles(std::istream& theStream);
	void loadPowerBlocPrinciples(std::istream& theStream);
	void loadSecessionNationMapperRules(const std::filesystem::path& filePath);
	void loadSecessionNationMapperRules(std::istream& theStream);
	void loadReleasables(const commonItems::ModFilesystem& modFS) { releasablesLoader.loadReleasables(modFS); }
	void loadReleasables(std::istream& theStream) { releasablesLoader.loadReleasables(theStream); }
	void loadCountryMapper(const std::shared_ptr<mappers::CountryMapper>& theCountryMapper);
	void importEU5Countries(const std::map<std::string, std::shared_ptr<EU5::Country>>& eu5Countries);
	void generateDecentralizedCountries(const ClayManager& clayManager, const PopManager& popManager);
	void convertAllCountries(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const LocalizationLoader& v3LocLoader,
		 const EU5::EU5LocalizationLoader& eu5LocLoader,
		 bool downTiers = false) const;
	void determineAndApplyWesternization(const mappers::CultureMapper& cultureMapper, Configuration::EUROCENTRISM eurocentrism);
	// After westernization, which settles who is decentralized.
	void generateSecessionNations(const ClayManager& clayManager,
		 const mappers::CultureMapper& cultureMapper,
		 const LocalizationLoader& v3LocLoader,
		 const std::map<std::string, std::shared_ptr<EU5::Country>>& deadCountries);
	void attemptColonialTagReplacement(const mappers::ColonialRegionMapper& colonialRegionMapper, const ClayManager& clayManager);
	void seatLandlessCountries(const ClayManager& clayManager) const; // after homelands are applied
	void setupTech();
	void setupLaws(const mappers::CultureMapper& cultureMapper, const ClayManager& clayManager);
	[[nodiscard]] const auto& getLawsMap() const { return lawMapper.getLaws(); }

	void convertDiplomacy(const std::vector<EU5::Agreement>& eu5Agreements, const date& conversionDate);
	[[nodiscard]] const auto& getAgreements() const { return agreements; }
	[[nodiscard]] const auto& getSubjectTypes() const { return subjectTypeLoader.getSubjectTypes(); } // the game's, not only those in use
	[[nodiscard]] const auto& getTreaties() const { return treaties; }
	void createPowerBlocs();
	void createHREPowerBloc(bool HREexists, bool decentralized, const std::map<std::string, std::string>& HRELocalizations);
	[[nodiscard]] const auto& getPowerBlocs() const { return powerBlocs; }
	void convertRivals();
	void convertTruces(const date& lastEU5Date);
	void convertWars(const std::map<long long, std::shared_ptr<EU5::War>>& eu5Wars);
	[[nodiscard]] const auto& getDiplomaticPlays() const { return diplomaticPlays; }

	void expandReleasablesFootprint(const ClayManager& clayManager);
	void alterReleasablesReligion();
	// Major formations (GER, ITA, SCA...) take in converted cultures that share their heritage and live on their land, and their
	// territory grows to wherever their cultures have homelands nearby.
	void loadMajorFormables(const commonItems::ModFilesystem& modFS) { majorFormablesLoader.loadMajorFormables(modFS); }
	void alterMajorFormables(const ClayManager& clayManager, const mappers::CultureMapper& cultureMapper);
	[[nodiscard]] const auto& getMajorFormables() const { return majorFormablesLoader.getMajorFormables(); }
	// Renamed colonies that keep their names: our tag -> the colonial tag set aside for us, should we break free.
	[[nodiscard]] const auto& getColonialRenames() const { return colonialRenames; }

	void incorporateStates(const mappers::CultureMapper& cultureMapper, const ClayManager& clayManager);
	void designateTreatyPorts(const ClayManager& clayManager, const date& conversionDate);
	void distributeColonialClaims(const ClayManager& clayManager);

	void alterIGIdeologies(const mappers::CultureMapper& cultureMapper, const mappers::ReligionMapper& religionMapper, const ClayManager& clayManager);
	void generateAIStrategies(const ClayManager& clayManager);
	void generateAISecretGoals(const ClayManager& clayManager);
	void convertCharacters(const date& conversionDate,
		 Configuration::STARTDATE startDate,
		 const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const EU5::EU5LocalizationLoader& eu5LocLoader);
	void addCountry(const std::pair<std::string, std::shared_ptr<Country>>& country) { countries.emplace(country); }

	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] std::shared_ptr<Country> getCountry(const std::string& v3Tag) const;
	[[nodiscard]] int getWorldPopCount() const;
	[[nodiscard]] static int getCountriesPopCount(std::vector<std::shared_ptr<Country>> theCountries);
	[[nodiscard]] bool isTagDecentralized(const std::string& v3Tag) const;
	[[nodiscard]] bool isTagVanillaDecentralized(const std::string& v3Tag) const; // decentralized in vanilla Vic3 itself, not just in DW.
	[[nodiscard]] bool isTagDWOnly(const std::string& v3Tag) const;					// a Decentralized World tag vanilla doesn't know.

  private:
	struct CultureCensus
	{
		std::map<std::string, std::map<std::string, long long>> people;	 // culture -> state -> people
		std::map<std::string, std::map<std::string, long long>> religions; // culture -> religion -> people
		std::map<std::string, long long> stateTotals;							 // state -> people
	};
	[[nodiscard]] static CultureCensus takeCultureCensus(const ClayManager& clayManager);
	[[nodiscard]] std::set<std::string> getCulturesWithNations(const mappers::CultureMapper& cultureMapper) const;
	[[nodiscard]] bool isLandedOrReleasable(const Country& country) const;
	[[nodiscard]] static std::map<std::string, std::vector<std::string>> getHomelandStates(const ClayManager& clayManager);
	[[nodiscard]] static std::shared_ptr<EU5::Country> findDeadNation(const std::string& culture,
		 const std::map<std::string, std::set<std::string>>& cultureRecord,
		 const std::map<std::string, std::shared_ptr<EU5::Country>>& deadCountries);
	[[nodiscard]] static int getRankWeight(const std::string& rank);
	[[nodiscard]] std::string getSecessionTag(const std::shared_ptr<EU5::Country>& deadNation) const;
	void foundSecessionNation(const std::string& culture,
		 const std::vector<std::string>& homelandStates,
		 const std::shared_ptr<EU5::Country>& deadNation,
		 const CultureCensus& census,
		 const ClayManager& clayManager,
		 const mappers::CultureMapper& cultureMapper,
		 const LocalizationLoader& v3LocLoader);
	[[nodiscard]] double calcWorldDevelopment() const;
	[[nodiscard]] static double determineLeadingPackTech(std::vector<std::pair<double, double>> techsAndPopulations, double leadingPackShare);
	void generateDecentralizedCountry(const std::string& culture, const std::vector<std::shared_ptr<SubState>>& subStates);
	static CulturalSubStates sortSubStatesByCultures(const ClayManager& clayManager, const PopManager& popManager);
	static std::string getDominantDemographic(const std::vector<Demographic>& demographics);
	void setupInstitutions(const std::shared_ptr<Country>& country) const;
	void grantLawFromGroup(const std::string& lawGroup, const std::shared_ptr<Country>& country) const;
	[[nodiscard]] std::set<std::string> getDecentralizedProvinces() const;
	[[nodiscard]] static bool bordersDecentralizedLands(const Country& country,
		 const ClayManager& clayManager,
		 const std::set<std::string>& decentralizedProvinces);
	// What convertDiplomacy dropped and why, for its summary.
	struct DiplomacyTally
	{
		int doubleSubjects = 0;
		int landlessAgreements = 0;
		int decentralizedAgreements = 0;
		int skippedArticles = 0;
		std::set<std::string> unknownTypes;
	};
	struct AgreementParties
	{
		std::string tag1;
		std::string tag2;
		std::shared_ptr<Country> country1;
		std::shared_ptr<Country> country2;
	};
	[[nodiscard]] std::optional<AgreementParties> getAgreementParties(const EU5::Agreement& agreement, DiplomacyTally& tally) const;
	void transcribeAgreement(const EU5::Agreement& agreement, const date& conversionDate, DiplomacyTally& tally);
	[[nodiscard]] bool bindSubject(const EU5::Agreement& agreement, const AgreementParties& parties, Agreement& newAgreement) const;
	void logDiplomacyTally(const DiplomacyTally& tally) const;
	[[nodiscard]] bool addTreatyArticle(const Agreement& agreement);
	[[nodiscard]] static bool isTreatyPortSite(const SubState& subState);
	[[nodiscard]] static bool bordersOwnLand(const Country& holder, const SubState& port, const ClayManager& clayManager);
	[[nodiscard]] static std::optional<std::string> pickPortCeder(const Country& holder, const SubState& port);
	struct BlocChains
	{
		std::map<std::string, std::set<std::string>> ownerSubjects; // owner -> its own subjects
		std::map<std::string, std::string> subjectOwner;				// subject -> owner
		std::map<std::string, date> startDates;							// owner -> when it got its first subject
	};
	[[nodiscard]] BlocChains collectBlocChains() const;
	[[nodiscard]] static std::map<std::string, std::set<std::string>> mergeBlocChains(BlocChains& chains);
	[[nodiscard]] std::optional<PowerBloc> formPowerBloc(const std::string& overlord, const std::set<std::string>& subjects, const BlocChains& chains) const;
	[[nodiscard]] bool leaveIsolationismTogether(Country& owner, const std::set<std::string>& subjects) const;
	[[nodiscard]] std::pair<std::string, std::set<std::string>> gatherHREMembers() const; // emperor, members
	void nameHREBloc(PowerBloc& bloc, const std::map<std::string, std::string>& HRELocalizations) const;
	[[nodiscard]] bool fitMajorFormable(const std::string& tag,
		 MajorFormablesEntry& formable,
		 const ClayManager& clayManager,
		 const std::map<std::string, mappers::CultureDef>& cultureDefs) const;
	[[nodiscard]] std::vector<std::pair<std::string, std::shared_ptr<Country>>> getReplaceableColonies() const;
	[[nodiscard]] bool isEU5CountryConvertedAndLanded(const std::string& eu5Tag) const;
	[[nodiscard]] std::map<std::string, std::string> getSubjectTypeBySubject() const;
	[[nodiscard]] std::optional<std::string> getWarringTag(const std::string& eu5Tag) const;
	[[nodiscard]] std::string pickDiplomaticPlay(long long warID, const EU5::War& war) const;
	void enlistBackers(const std::vector<std::string>& eu5Tags, std::set<std::string>& inPlay, std::vector<std::string>& backers) const;
	[[nodiscard]] std::optional<std::string> fitDiplomaticPlay(const std::string& play,
		 const Country& initiator,
		 const Country& target,
		 const std::map<std::string, std::string>& subjectTypeBySubject) const;
	[[nodiscard]] bool mayStartPlays(const Country& country, const std::map<std::string, std::string>& subjectTypeBySubject) const;
	[[nodiscard]] std::string adjustDiplomaticPlay(const std::string& play, const Country& initiator, const Country& target) const;
	[[nodiscard]] static bool claimsCapital(const std::string& claimant, const Country& country);
	[[nodiscard]] bool isValidForColonialReplacement(const std::string& tag) const;
	void changeTag(const std::string& replacement, const std::string& tag);
	[[nodiscard]] std::string generatePowerBlockSuffix(const std::string& tag, const std::string& identity) const;

	std::map<std::string, std::shared_ptr<Country>> countries;
	std::vector<Agreement> agreements;
	std::vector<Treaty> treaties;
	std::vector<PowerBloc> powerBlocs;
	std::vector<DiplomaticPlay> diplomaticPlays;

	std::set<std::string> dynamicTags; // vanilla's D00..D99, reserved for countries spawned mid-game.

	std::shared_ptr<mappers::CountryMapper> countryMapper;
	mappers::CountryTierMapper countryTierMapper;
	MajorFormablesLoader majorFormablesLoader;
	ReleasablesLoader releasablesLoader;
	mappers::PopulationSetupMapper populationSetupMapper;
	mappers::IdeaEffectsMapper ideaEffectMapper;
	mappers::TechSetupMapper techSetupMapper;
	mappers::ColonialTagMapper colonialTagMapper;
	mappers::LawMapper lawMapper;
	mappers::IGIdeologiesMapper igIdeologiesMapper;
	mappers::AIStrategyMapper aiStrategyMapper;
	mappers::AISecretGoalMapper aiSecretGoalMapper;
	mappers::CharacterTraitMapper characterTraitMapper;
	mappers::DiplomaticMapper diplomaticMapper;
	mappers::CasusBelliMapper casusBelliMapper;
	mappers::SecessionNationMapper secessionNationMapper;
	mappers::PowerBlocMapper powerBlocMapper;
	PoliticalDefinesLoader politicalDefines;
	SubjectTypeLoader subjectTypeLoader;
	TreatyArticleLoader treatyArticleLoader;
	PowerBlocPrincipleLoader powerBlocPrincipleLoader;
	VanillaDiplomacyLoader vanillaDiplomacyLoader;
	VanillaCountryHistoryLoader vanillaCountryHistoryLoader;
	VanillaPopulationHistoryLoader vanillaPopulationHistoryLoader;
	VanillaCharacterLoader vanillaCharacterLoader;
	VanillaDiplomaticPlayLoader vanillaDiplomaticPlayLoader;

	std::map<std::string, std::string> colonialRenames; // our tag -> reserved colonial tag
};
} // namespace V3
#endif // POLITICAL_MANAGER_H
