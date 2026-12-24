#ifndef V3_SUBSTATE_H
#define V3_SUBSTATE_H
#include "ClayManager/ClayMapTypedefs.h"
#include "EconomyManager/Building/Building.h"
#include "EconomyManager/Building/BuildingGroups.h"
#include "Loaders/LawLoader/Law.h"
#include "Loaders/TechLoader/Tech.h"
#include "PopManager/Demographic.h"
#include "PopManager/Pops/SubStatePops.h"
#include "SourceProvinceData.h"
#include "StateModifier.h"
#include <optional>

/* A Substate is a cross-section across a set of chunks where all relevant chunk provinces fall within a geographical V3 state.
 * This means, if 5 eu5 locations generated 5 vic3 chunks, those portions of those chunks that fall within a STATE_ALABAMA and belong
 * to a single owner would merge into a single TAG's STATE_ALABAMA substate, (bound by its single owner - TAG).
 * A substate can be as big as a geographical state, or as small as a single province within it.
 */

namespace EU5
{
class CultureLoader;
class ReligionLoader;
} // namespace EU5
namespace mappers
{
class BuildingMapper;
class CultureMapper;
class ReligionMapper;
} // namespace mappers
namespace V3
{
class Country;
class Chunk;
class State;
class ClayManager;

// EU5 pop sizes are in thousands (a pop of size 2.5 is 2500 people). Checked on a 1.4.9 save: Sweden's pops sum to ~625 at 1337.
constexpr double EU5PopSizeUnit = 1000.0;

class SubState
{
  public:
	SubState() = default;
	SubState(std::shared_ptr<State> theHomeState, ProvinceMap theProvinces);

	void setHomeState(const std::shared_ptr<State>& theState) { homeState = theState; }
	void setOwner(const std::shared_ptr<Country>& theOwner) { owner = theOwner; }
	void setCapital() { capital = true; }
	void addHistoricalCapitals(const std::set<std::string>& theCapitals) { eu5capitals = theCapitals; }
	void setProvinces(const ProvinceMap& theProvinces);
	void setSubStateTypes(const std::set<std::string>& theTypes);
	void addClaim(const std::string& tag) { claims.emplace(tag); }
	void setClaims(const std::set<std::string>& theClaims) { claims = theClaims; }

	void setSourceOwnerTag(const std::string& sourceTag) { sourceOwnerTag = sourceTag; }
	void setWeight(double theWeight) { weight = theWeight; }
	void setSourceProvinceData(const std::vector<std::pair<SourceProvinceData, double>>& theData) { weightedSourceProvinceData = theData; }

	void setMarketCapital() { marketCapital = true; }
	void setPortSite() { portSite = true; }
	void setVanillaSubState() { vanillaSubState = true; }
	void setLandshare(const double theLandshare) { landshare = theLandshare; }
	void setResource(const std::string& theResource, const int theAmount) { resources[theResource] = theAmount; }
	void setDemographics(const std::vector<Demographic>& demos) { demographics = demos; }
	void setSourcePops(const std::vector<EU5::Pop>& thePops) { sourcePops = thePops; }
	void setSubStatePops(const SubStatePops& thePops) { subStatePops = thePops; }
	void setAsideImportedPops() // EU5's people take over, the vanilla or DW ones wait in case EU5's come to nothing.
	{
		importedPops = subStatePops;
		subStatePops = SubStatePops();
	}
	bool restoreImportedPops();
	void addPop(const Pop& pop) { subStatePops.addPop(pop); }
	void addPops(const std::vector<Pop>& pops) { subStatePops.addPops(pops); }
	void setJob(const std::string& job, const double amount) { estimatedJobs[job] = amount; }
	void addJob(const std::string& job, const double amount) { estimatedJobs[job] += amount; }
	void setVanillaPopCount(const int popCount) { vanillaPopCount = popCount; }

	void setIndustryWeight(const double theIndustryWeight) { industryWeight = theIndustryWeight; }
	void setCPBudget(const int theCPBudget) { CPBudget = theCPBudget; }
	void setOriginalCPBudget(const int theCPBudget) { originalCPBudget = theCPBudget; }
	void spendCPBudget(const int theCPExpense) { CPBudget -= theCPExpense; }
	void addBuilding(const std::shared_ptr<Building>& building) { buildings.push_back(building); }
	void dropUnbuiltBuildings();
	void addUrbanCenters(const double theUrbanCenters) { urbanCenters += theUrbanCenters; }
	void setWorkforceCap(const double theCap) { workforceCap = theCap; }
	void addEmployment(const double theWorkers) { employment += theWorkers; }
	void setVanillaBuildingElements(const std::vector<std::string>& elements) { vanillaBuildingElements = elements; }
	void calculateInfrastructure(const StateModifiers& theStateModifiers, const std::map<std::string, Tech>& techMap, int popPerInfrastructure);

	void gatherPossibleBuildings(const std::map<std::string, Building>& templateBuildings,
		 const BuildingGroups& buildingGroups,
		 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
		 const mappers::BuildingMapper& buildingMapper,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap,
		 double traitStrength);
	void weightBuildings(const BuildingGroups& buildingGroups,
		 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
		 const mappers::BuildingMapper& buildingMapper,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap,
		 double traitStrength);

	// EU5 pops come in raw. We sterilize them against garbage, map their cultures and religions into Vic3 ones, keep them as
	// sourcePops and build demographics from them. Defaults are Vic3 culture and religion (vanilla state's), the last line of defense.
	void convertDemographics(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& defaultCulture,
		 const std::string& defaultReligion);
	// What converting demographics had to fix, pop by pop. Each fix is a debug line, PopManager adds them up into one warning each.
	struct DemographicFixes
	{
		int brokenSizes = 0;
		int invalidCultures = 0;
		int invalidReligions = 0;
		int unknownCultures = 0;
		int unknownReligions = 0;
		int unmatchedCultures = 0;
	};
	[[nodiscard]] const auto& getDemographicFixes() const { return demographicFixes; }
	void generatePops(int totalAmount, int slaveAmount);		// Vanilla population: absolute numbers from outside, colors from demographics.
	int generatePopsFromSource(double populationMultiplier); // Save population: EU5 pops as they are. Returns how many it dropped.

	[[nodiscard]] const auto& getHomeState() const { return homeState; }
	[[nodiscard]] const auto& getOwner() const { return owner; }
	[[nodiscard]] auto isCapital() const { return capital; }
	[[nodiscard]] const auto& getHistoricalCapitals() const { return eu5capitals; }
	[[nodiscard]] std::set<std::string> getProvinceIDs() const;
	[[nodiscard]] const auto& getProvinces() const { return provinces; }
	[[nodiscard]] const auto& getSubStateTypes() const { return subStateTypes; }
	[[nodiscard]] const auto& getClaims() const { return claims; }

	[[nodiscard]] const auto& getSourceOwnerTag() const { return sourceOwnerTag; }
	[[nodiscard]] const auto& getWeight() const { return weight; }
	[[nodiscard]] const auto& getSourceProvinceData() const { return weightedSourceProvinceData; }

	[[nodiscard]] const auto& getLandshare() const { return landshare; }
	[[nodiscard]] const auto& getInfrastructure() const { return infrastructure; }
	[[nodiscard]] int getResource(const std::string& theResource) const;
	[[nodiscard]] double getTerrainFrequency(const std::string& theTerrain) const;
	[[nodiscard]] double getOverPopulation() const;
	[[nodiscard]] const auto& getTerrainFrequencies() { return terrainFrequency; }
	[[nodiscard]] const auto& getDemographics() const { return demographics; }
	[[nodiscard]] const auto& getSourcePops() const { return sourcePops; }
	[[nodiscard]] const auto& getSubStatePops() const { return subStatePops; }
	[[nodiscard]] const auto& getImportedPops() const { return importedPops; }
	[[nodiscard]] double getJob(const std::string& job) const;
	[[nodiscard]] const auto& getEstimatedJobs() const { return estimatedJobs; }
	[[nodiscard]] const auto& getVanillaPopCount() const { return vanillaPopCount; }
	[[nodiscard]] std::optional<std::string> getPrimaryCulture() const;

	[[nodiscard]] const auto& getIndustryWeight() const { return industryWeight; }
	[[nodiscard]] const auto& getCPBudget() const { return CPBudget; }
	[[nodiscard]] const auto& getBuildings() const { return buildings; }
	[[nodiscard]] const auto& getUrbanCenters() const { return urbanCenters; }
	[[nodiscard]] const auto& getVanillaBuildingElements() const { return vanillaBuildingElements; }
	[[nodiscard]] double calcBuildingWeight(const Building& building,
		 const BuildingGroups& buildingGroups,
		 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
		 const mappers::BuildingMapper& buildingMapper,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap,
		 double traitStrength) const;
	[[nodiscard]] bool hasValidBuildings(const BuildingGroups& buildingGroups,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap) const;
	[[nodiscard]] int getBuildingCapacity(const Building& building,
		 const BuildingGroups& buildingGroups,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap) const;
	[[nodiscard]] double getTotalDev() const;

	[[nodiscard]] auto isVanillaSubState() const { return vanillaSubState; }
	// Vic3 incorporates every state history doesn't say otherwise about, and until we incorporate states ourselves, so do we.
	[[nodiscard]] auto isIncorporated() const { return !subStateTypes.contains("unincorporated"); }
	[[nodiscard]] auto isTreatyPort() const { return treatyPort; }
	[[nodiscard]] auto isMarketCapital() const { return marketCapital; }
	[[nodiscard]] auto isPortSite() const { return portSite; }
	[[nodiscard]] const auto& getWorkforceCap() const { return workforceCap; }
	[[nodiscard]] const auto& getEmployment() const { return employment; }
	[[nodiscard]] double getAvailableWorkforce() const { return std::max(0.0, workforceCap - employment); }
	[[nodiscard]] bool isCoastal() const;

	[[nodiscard]] std::optional<std::string> getOwnerTag() const;
	[[nodiscard]] const std::string& getHomeStateName() const;

	[[nodiscard]] bool isStagedForMinorities() const { return stageForMinorities; }
	void setStageForMinorities(const bool stage) { stageForMinorities = stage; }

	[[nodiscard]] static bool greaterBudget(const std::shared_ptr<SubState>& lhs, const std::shared_ptr<SubState>& rhs);

	void setIncorporated(bool status);
	void setTreatyPort();
	void vacateTreatyPortPops();

  private:
	[[nodiscard]] static bool isValidDemographicToken(const std::string& token);
	[[nodiscard]] static std::optional<std::string> getDominantToken(const std::map<std::string, double>& census);
	void calculateTerrainFrequency();
	[[nodiscard]] double getPopInfrastructure(const std::map<std::string, Tech>& techMap, int popPerInfrastructure) const;
	[[nodiscard]] std::pair<int, double> getStateInfrastructureModifiers(const StateModifiers& theStateModifiers) const;

	[[nodiscard]] std::vector<EU5::Pop> sterilizeSourcePops(const SourceProvinceData& sourceData,
		 const std::string& defaultCulture,
		 const std::string& defaultReligion,
		 DemographicFixes& fixes) const;
	[[nodiscard]] static std::pair<std::optional<std::string>, std::optional<std::string>> getLocationDemographics(const SourceProvinceData& sourceData);
	[[nodiscard]] std::pair<std::string, std::string> getOwnerDemographics() const;
	[[nodiscard]] EU5::Pop mapSourcePop(const EU5::Pop& pop,
		 const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& defaultCulture,
		 const std::string& defaultReligion,
		 DemographicFixes& fixes) const;

	void sortBuildingsByWeight();

	[[nodiscard]] double calcBuildingTerrainWeight(const std::string& building,
		 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers) const;
	[[nodiscard]] double calcBuildingEU5Weight(const Building& building,
		 const mappers::BuildingMapper& buildingMapper,
		 const BuildingGroups& buildingGroups) const;
	[[nodiscard]] double calcBuildingTraitWeight(const Building& building, const std::map<std::string, StateModifier>& traitMap, double traitStrength) const;
	[[nodiscard]] double calcBuildingInvestmentWeight(const Building& building) const;
	[[nodiscard]] double calcBuildingIndustrialWeight(const Building& building, const BuildingGroups& buildingGroups) const;
	[[nodiscard]] double calcBuildingIncorporationWeight(const Building& building, const BuildingGroups& buildingGroups) const;
	[[nodiscard]] double calcBuildingOverPopulationWeight(const Building& building, const BuildingGroups& buildingGroups) const;
	[[nodiscard]] bool isBuildingValid(const Building& building,
		 const BuildingGroups& buildingGroups,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap) const;
	[[nodiscard]] bool canSupportBuilding(const Building& building) const;
	[[nodiscard]] bool canConstructBuilding(const Building& building) const;
	[[nodiscard]] bool hasCapacity(const Building& building,
		 const BuildingGroups& buildingGroups,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap) const;
	[[nodiscard]] int getRGOCapacity(const Building& building) const;
	[[nodiscard]] int getGovCapacity(const std::string& building, // barracks, ports things that have max capacities based on laws/tech/traits
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, Tech>& techMap,
		 const std::map<std::string, StateModifier>& traitMap) const;
	[[nodiscard]] bool hasRGO(const Building& building, const BuildingGroups& buildingGroups) const;

	std::shared_ptr<State> homeState; // home state
	std::shared_ptr<Country> owner;
	bool capital = false;
	std::set<std::string> eu5capitals;	 // these eu5 tags had a capital in roughly this spot.
	ProvinceMap provinces;					 // V3 province codes
	std::set<std::string> subStateTypes; // incorporated, unincorporated...
	bool treatyPort = false;				 // Not a state type since 1.15: a treaty makes those.

	std::optional<std::string> sourceOwnerTag; // we may or may not have this, depending on where substate is imported from.
	std::optional<double> weight;					 // imported scaled sourceProvinceWeight from whatever source location(s) point generally here.
	std::vector<std::pair<SourceProvinceData, double>> weightedSourceProvinceData;

	bool vanillaSubState = false; // Is this substate imported from vanilla?
	bool marketCapital = false;
	bool portSite = false;									// Does this substate get a hardcoded port? See ClayManager::designatePortSites.
	double landshare = 0.0;									// % of State's resources that are substate's
	double infrastructure = 0.0;							// limits the amount of industry a substate can support
	std::map<std::string, int> resources;				// potential for a given resource based on landshare. {building_group -> #}
	std::map<std::string, double> terrainFrequency; // Normalized vector (math-wise) of terrain in substate as %
	std::vector<Demographic> demographics;
	DemographicFixes demographicFixes;
	std::vector<EU5::Pop> sourcePops; // sterilized EU5 pops, already scaled to this substate's share of the chunks.
	SubStatePops subStatePops;
	SubStatePops importedPops;							// vanilla or DW people set aside for EU5's
	int vanillaPopCount = 0;							// What pop of substate would be without adjustments
	std::map<std::string, double> estimatedJobs; // An estimated count of all pop's jobs, including dependents.

	double industryWeight = 0;								  // Share of owner's industry a substate should get, not normalized
	int CPBudget = 0;											  // Construction Points for a substate to spend on its development
	int originalCPBudget = 0;								  // Used in Building Weight calculations
	std::vector<std::shared_ptr<Building>> buildings; // buildings available to build in the subState
	double workforceCap = 0;								  // working adults our buildings may employ here, see EconomyManager::capWorkforce.
	double employment = 0;									  // working adults our buildings (and their urban centers) already employ here.
	double urbanCenters = 0;								  // Accumulated levels of Urban Centers

	std::vector<std::string> vanillaBuildingElements; // vanilla buildings for this substate, ready for direct dump.
	std::set<std::string> claims;

	bool stageForMinorities = false; // runtime flag for pop processing
};
} // namespace V3

#endif // V3_SUBSTATE_H
