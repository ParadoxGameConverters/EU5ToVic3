#ifndef EU5_COUNTRY_MANAGER_H
#define EU5_COUNTRY_MANAGER_H
#include "Configuration.h"
#include "EU5Country.h"
#include "Parser.h"
#include <map>
#include <memory>
#include <optional>

/* countries={ tags={ 0=DUMMY 1=PIR 3=SWE ... } database={ 0={...} 3={...} } } - tags and countries arrive separately, keyed by the
 * same ID, and the rest of the save speaks only in IDs. We keep both indices: by ID for the linker, by tag for everyone else.
 */

namespace mappers
{
class NationMergeMapper;
class MergeBlock;
class ColonialCleanupMapper;
class CoastalMapper;
} // namespace mappers
namespace EU5
{
class CultureManager;
class ReligionManager;
class ProvinceManager;
class CharacterManager;
class DiplomacyManager;
class InternationalOrganizationManager;
class EU5LocalizationLoader;
class AdvanceLoader;
class RegionManager;
class CountrySetupLoader;
class CountryManager: commonItems::parser
{
  public:
	CountryManager() = default;

	void loadCountries(std::istream& theStream);
	// loan_manager={ database={ 123={ amount=53.0 borrower=354 lender=12 ... } 124=none } } - loans and government bonds alike, all debt
	// of their borrower, and money due to their lender if they have one. The save has them before the countries, so they wait for linkLoans.
	void loadLoans(std::istream& theStream);

	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] const auto& getCountriesByID() const { return countriesByID; }
	[[nodiscard]] const auto& getDeadCountries() const { return deadCountries; } // disposed of by filterDeadNations, names and all.
	[[nodiscard]] std::shared_ptr<Country> getCountry(int theID) const;
	[[nodiscard]] std::shared_ptr<Country> getCountry(const std::string& theTag) const;
	// The country, or whoever ate it in merges and colonial cleanup, even if it was disposed of as dead since.
	[[nodiscard]] std::shared_ptr<Country> getSurvivor(int theID) const;

	// the weave
	void linkCultures(const CultureManager& cultureManager) const;
	void linkReligions(const ReligionManager& religionManager) const;
	void linkLocations(const ProvinceManager& provinceManager) const;
	void linkCharacters(const CharacterManager& characterManager) const;
	void linkDiplomacy(const DiplomacyManager& diplomacyManager) const;
	void linkInternationalOrganizations(const InternationalOrganizationManager& organizationManager) const;
	void linkAdvances(const AdvanceLoader& advanceLoader) const;
	void linkLoans() const;
	void injectLocalizations(const EU5LocalizationLoader& localizationLoader) const;
	// A country whose save color is not the setup color of its tag, flag or definition was repainted in EU5.
	void flagCustomColors(const CountrySetupLoader& countrySetupLoader) const;
	// A country going by the name of another tag (setup or formable) keeps that name over the vanilla Vic3 one.
	void flagCustomNames(const CountrySetupLoader& countrySetupLoader) const;
	void mergeNations(const mappers::NationMergeMapper& nationMergeMapper,
		 const ProvinceManager& provinceManager,
		 const RegionManager& regionManager,
		 const InternationalOrganizationManager& organizationManager,
		 DiplomacyManager& diplomacyManager);
	// Colonial cleanup. It runs on each colonial continent listed in colonial_cleanup.txt (the Americas, Siberia, Australia, southern
	// Africa), for each colonizer there: a country holding land on that continent with its capital somewhere else. In order:
	// 1. The colonizer's colonies and other subjects based on the continent are sorted by the EU5 region their capital is in.
	// 2. Extreme only: in each region they unite into one, a colony if there is one there.
	// 3. The colonizer's land on the continent goes to whichever of its colonies grows into it first overland. Extreme: the subjects
	//    united in step 2 grow as well, and land none of them reached goes to the one in its region all the same.
	// 4. Absorb only: whichever of those colonies and subjects connects to the colonizer's capital overland, across the colonizer's
	//    own land, its subjects off the continent or those absorbed before it, joins the colonizer. Subjects based off the continent
	//    are only passed through, never eaten.
	void cleanUpColonies(const mappers::ColonialCleanupMapper& colonialCleanupMapper,
		 const RegionManager& regionManager,
		 const ProvinceManager& provinceManager,
		 const mappers::CoastalMapper& locationAdjacencies,
		 bool extreme,
		 bool absorb = false) const;
	// Countries holding less than half a Vic3 state, all told, join a neighbor in one of their states: one of their people
	// when free, one with the same overlord (or the overlord itself) when a subject. locationStates lists each EU5 location's Vic3
	// provinces by the state they're in, stateSizes counts each state's provinces.
	// Unlike everything else here, this runs from V3World, after the EU5 world is done: a fragment is measured in Vic3 states, which
	// only exist once the Vic3 map and the province mappings are loaded. It still merges EU5 countries, before Vic3 cuts the land into
	// substates, so that everything from there on sees the merged countries.
	void mergeStateFragments(const std::map<std::string, std::vector<std::string>>& locationStates,
		 const std::map<std::string, int>& stateSizes,
		 const ProvinceManager& provinceManager) const;
	// Empty nations always go. Landless ones go by the option: none, the dead whose people nobody else holds on their cores, or all.
	void filterDeadNations(Configuration::DEADCORES removeType, const ProvinceManager& provinceManager);

  private:
	[[nodiscard]] static std::string resolveReferences(const std::string& text,
		 const std::string& language,
		 const std::string& base,
		 const EU5LocalizationLoader& localizationLoader);
	[[nodiscard]] static std::optional<std::string> resolveReference(const std::string& key,
		 const std::string& language,
		 const std::string& base,
		 const EU5LocalizationLoader& localizationLoader);
	[[nodiscard]] static std::optional<std::string> lookUpText(const std::string& key,
		 const std::string& language,
		 const EU5LocalizationLoader& localizationLoader);
	[[nodiscard]] static std::string tidySpaces(const std::string& text);
	void registerKeys();
	void assignTags();
	// Rulers, heirs and consorts.
	void linkCourts(const CharacterManager& characterManager) const;
	void linkCommanders(const CharacterManager& characterManager) const;
	// Each returns how many it handed out.
	[[nodiscard]] int linkRivals(const DiplomacyManager& diplomacyManager) const;
	[[nodiscard]] int linkTruces(const DiplomacyManager& diplomacyManager) const;
	[[nodiscard]] std::shared_ptr<Country> pickMergeMaster(const mappers::MergeBlock& mergeBlock,
		 const std::set<std::string>& masters,
		 const RegionManager& regionManager) const;
	void mergeBlockIntoMaster(const mappers::MergeBlock& mergeBlock,
		 Country& master,
		 const std::set<std::string>& masters,
		 const ProvinceManager& provinceManager,
		 const RegionManager& regionManager) const;
	[[nodiscard]] std::vector<std::shared_ptr<Country>> findSmallFry(const mappers::MergeBlock& mergeBlock,
		 const Country& master,
		 size_t masterSize,
		 const std::set<std::string>& masters,
		 const RegionManager& regionManager) const;
	[[nodiscard]] static bool hasCapitalInBlock(const Country& country, const mappers::MergeBlock& mergeBlock, const RegionManager& regionManager);
	void uniteShogunate(const std::string& shogunateMaster,
		 const ProvinceManager& provinceManager,
		 const InternationalOrganizationManager& organizationManager,
		 DiplomacyManager& diplomacyManager);
	void eatCountry(Country& master, Country& target, const ProvinceManager& provinceManager) const;
	// The country goes by the new tag from now on, everywhere: here, on the map and in its pacts. Whoever held that tag before is
	// eaten and gone.
	void retagCountry(const std::shared_ptr<Country>& country,
		 const std::string& newTag,
		 const ProvinceManager& provinceManager,
		 DiplomacyManager& diplomacyManager);

	// A colonizer's subjects on one continent, by the EU5 region their capital is in.
	struct ColonialSubjects
	{
		std::map<std::string, std::vector<std::shared_ptr<Country>>> coloniesByRegion;
		std::map<std::string, std::vector<std::shared_ptr<Country>>> otherSubjectsByRegion; // fiefdoms, vassals, tributaries
		std::vector<std::shared_ptr<Country>> colonies;
	};
	struct ColonialCleanupTally
	{
		int handedOver = 0;
		int keptBack = 0;
		int united = 0;
		int folded = 0;
		int absorbed = 0;
	};
	// Colonial cleanup, step 1: the colonizer's colonies and other subjects based on this continent, by region.
	[[nodiscard]] ColonialSubjects sortColonialSubjects(const Country& country, const std::string& region, const RegionManager& regionManager) const;
	// Step 2, extreme only: one colony per colonizer and region.
	void uniteRegionalSubjects(const Country& country, ColonialSubjects& subjects, const ProvinceManager& provinceManager, ColonialCleanupTally& tally) const;
	// Step 3: the colonizer's land on this continent goes to its colonies.
	static void handOverColonialLand(Country& country,
		 const std::string& region,
		 const ColonialSubjects& subjects,
		 const RegionManager& regionManager,
		 const mappers::CoastalMapper& locationAdjacencies,
		 bool extreme,
		 ColonialCleanupTally& tally);
	// Which colony reaches which of the colonizer's locations first, growing overland a location at a time.
	[[nodiscard]] static std::map<std::string, std::shared_ptr<Country>> spreadColonies(const std::map<std::string, std::shared_ptr<Location>>& holdings,
		 const std::vector<std::shared_ptr<Country>>& colonies,
		 const std::string& region,
		 const RegionManager& regionManager,
		 const mappers::CoastalMapper& locationAdjacencies);
	// Step 4, absorb only: colonies and subjects on this continent connected to the colonizer's capital overland join it.
	void absorbSubjectsNextDoor(Country& country,
		 const std::string& region,
		 const ColonialSubjects& subjects,
		 const RegionManager& regionManager,
		 const ProvinceManager& provinceManager,
		 const mappers::CoastalMapper& locationAdjacencies,
		 bool extreme,
		 ColonialCleanupTally& tally) const;
	// Our colonies and subjects based on this continent, the ones that may join us.
	[[nodiscard]] static std::vector<std::shared_ptr<Country>> gatherAbsorbCandidates(const ColonialSubjects& subjects, bool extreme);
	// Our land off this continent, and our subjects' there, as far as it reaches our capital overland.
	[[nodiscard]] std::set<std::string> mapHome(const Country& country,
		 const std::string& region,
		 const RegionManager& regionManager,
		 const mappers::CoastalMapper& locationAdjacencies) const;
	// Whether the location borders any of the area.
	[[nodiscard]] static bool touches(const std::string& locationName, const std::set<std::string>& area, const mappers::CoastalMapper& locationAdjacencies);
	// Moves into reached whatever of area connects to it overland, through area itself.
	static void spreadAcross(std::set<std::string>& reached, std::set<std::string>& area, const mappers::CoastalMapper& locationAdjacencies);
	// Candidates touching home join us, and their land becomes home. Tells whether anyone joined.
	[[nodiscard]] bool absorbCandidatesTouchingHome(Country& country,
		 const std::vector<std::shared_ptr<Country>>& candidates,
		 std::set<std::string>& home,
		 const ProvinceManager& provinceManager,
		 const mappers::CoastalMapper& locationAdjacencies,
		 ColonialCleanupTally& tally) const;
	void disposeLandlessNations(Configuration::DEADCORES removeType, const ProvinceManager& provinceManager);
	[[nodiscard]] bool cultureSurvivesInCores(const Country& country, const ProvinceManager& provinceManager) const;
	[[nodiscard]] static bool isSameColor(const commonItems::Color& a, const commonItems::Color& b);
	[[nodiscard]] static int sumHoldings(const std::map<std::string, int>& held);
	[[nodiscard]] static bool isFragment(const std::map<std::string, int>& held, const std::map<std::string, int>& stateSizes);
	// Each country's holdings by Vic3 state, in Vic3 provinces. Countries holding none aren't listed.
	[[nodiscard]] std::map<std::string, std::map<std::string, int>> countStateHoldings(
		 const std::map<std::string, std::vector<std::string>>& locationStates) const;
	[[nodiscard]] std::shared_ptr<Country> pickFragmentHost(const Country& fragment, const std::map<std::string, std::map<std::string, int>>& holdings) const;
	// The candidate's provinces in the states the fragment holds a part of.
	[[nodiscard]] static int countSharedProvinces(const std::map<std::string, int>& candidateStates, const std::map<std::string, int>& fragmentStates);
	// A free fragment goes to its own people, a subject to its overlord or a fellow subject of it.
	[[nodiscard]] static bool mayHostFragment(const std::string& tag, const Country& candidate, const Country& fragment);

	parser tagsParser;
	parser databaseParser;

	std::map<int, std::string> tags;
	std::map<int, std::shared_ptr<Country>> countriesByID;
	std::map<int, int> assimilatorIDs; // eaten country -> who ate it
	std::map<std::string, std::shared_ptr<Country>> countries;
	std::map<std::string, std::shared_ptr<Country>> deadCountries;
	std::map<int, double> debtsByCountryID;	// from loadLoans, until linkLoans hands them out.
	std::map<int, double> creditsByCountryID; // the same loans, owed to the bank houses that lent them.
};
} // namespace EU5

#endif // EU5_COUNTRY_MANAGER_H
