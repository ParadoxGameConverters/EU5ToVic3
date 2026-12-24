#ifndef ECONOMY_MANAGER_H
#define ECONOMY_MANAGER_H
#include "Building/Building.h"
#include "Building/BuildingGroups.h"
#include "BuildingMapper/BuildingMapper.h"
#include "BuildingMapper/ProductionMethodMapper/ProductionMethodMapper.h"
#include "ClayManager/State/StateModifier.h"
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "Demand/MarketTracker.h"
#include "EconomyManager/Building/ProductionMethods/ProductionMethod.h"
#include "EconomyManager/Building/ProductionMethods/ProductionMethodGroup.h"
#include "Loaders/BuildingLoader/OwnershipLoader/OwnershipLoader.h"
#include "Loaders/DefinesLoader/EconDefinesLoader.h"
#include "Loaders/DefinesLoader/Vic3DefinesLoader.h"
#include "Loaders/DemandLoader/DemandLoader.h"
#include "Loaders/NationalBudgetLoader/NationalBudgetLoader.h"
#include "Loaders/PopLoader/PopTypeLoader.h"
#include "Loaders/TechLoader/TechLoader.h"
#include "PoliticalManager/PoliticalManager.h"
#include "ReligionMapper/ReligionDefinitionLoader/ReligionDef.h"

namespace V3
{
class Country;
class Sector;
/*
 * PreReqs: Clay(Substates merged under the right country), Pops, Laws, Tech, Port sites all must be converted first.
 *
 * Primarily handles buildings. Left unchecked, a converted economy starts with factories nobody can staff, a port in every coastal
 * state, a bureaucracy bigger than needed and a treasury that goes bankrupt within years. So stability is built into the flow:
 *  - Workforce cap. A substate's buildings may employ at most max_employment_ratio (econ_defines.txt) of its working adults, counted
 *    as population x WORKING_ADULT_RATIO_BASE (Vic3 defines, no women-in-workforce bonus). Urban centers spawned by urban buildings
 *    count too. Subsistence buildings take everyone else.
 *  - Only buildings the owner can run. A building whose every production method group has no PM the owner has the techs and laws for
 *    is never placed, and we run the most basic PMs (first legal in each group) unless production_method_rules.txt says otherwise.
 *  - Bureaucracy sized to the need, rounded down, never above.
 *  - Ports only where ClayManager::designatePortSites put them: one per landmass a country holds.
 *  - Treasury check. A static weekly projection (see projectBudget) of taxes against wages and inputs of everything the treasury pays
 *    for (bg_government, bg_military...). Countries projecting less than budget_margin to spare lose government-funded levels, army
 *    first, administration last, until they do.
 *
 * 1. Load in centralized countries.
 * 2. Read in Mappers & Configs.
 * 3. For each centralized country get a CP budget: construction points per person (global CP over reference population), scaled by
 *    civilization level and production tech. A 1337 world has fewer people and less tech than 1836, so it gets less, as it should.
 * 4. For each substate in a centralized country get a CP budget based on EU5 development, terrain and state modifiers.
 * 5. Figure out the "national budget" of each country using the sector blueprints in NationalBudgetLoader.
 * 5b. NationalBudget is a list of sectors like 30% Farming, 25% Light Industry, etc.
 * 5c. Each Sector has a list of buildings that fall under it.
 * 6. Prepare country specific estimates. PMs used, buildings the country can run, people per level, ownership fractions.
 * 7. Bureaucracy and ports, both hardcoded and both under the workforce cap.
 * 8. Each Substate scores buildings based on market demand, EU5 buildings and raw materials, terrain, state modifiers, and other factors.
 * 8b. Only buildings that are valid (resource/tech/workforce-wise) are scored.
 * 9. A negotiation between the states and their country about what to build.
 * 9b. The state w/ the most CP asks to build it's highest scoring building.
 * 9c. The country says, that building is in sector A and as a country we have X CP to spend in that sector.
 * 9d. The state then builds as many buildings of that kind as it can, limited by capacity, workforce, packet size and sector CP.
 * 9e. A bunch of small details that make this flow until all CP is assigned. Repeat for each country.
 * 10. Set Production Methods: rules from a config file, the most basic legal PM everywhere else.
 * 11. Balance the treasuries.
 * 12. Now that buildings are built and trimmed, we assign investors/owners using ownership sector blueprints.
 */

struct BudgetProjection
{
	double income = 0;	// GBP a week, taxes.
	double expenses = 0; // GBP a week, wages and inputs of government-funded buildings.
	[[nodiscard]] double getBalance() const { return income - expenses; }
};

class EconomyManager
{
  public:
	EconomyManager() = default;
	void loadCentralizedStates(const std::map<std::string, std::shared_ptr<Country>>& countries);
	void loadMappersAndConfigs(const commonItems::ModFilesystem& modFS, const std::filesystem::path& filePath = "");

	// Finds people without land to work, and with resettle moves them to where their country has some left.
	void settleLandless(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const std::map<std::string, Law>& lawsMap,
		 const Vic3DefinesLoader& defines,
		 bool resettle) const;
	void assignCountryCPBudgets(const PoliticalManager& politicalManager, Configuration::ECONOMY economyType = Configuration::ECONOMY::CivLevel) const;
	void assignSubStateCPBudgets(Configuration::ECONOMY economyType = Configuration::ECONOMY::CivLevel) const;
	void balanceNationalBudgets() const;
	void buildBuildings(const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, mappers::CultureDef>& cultures,
		 const std::map<std::string, mappers::ReligionDef>& religions,
		 const Vic3DefinesLoader& defines) const;
	void setPMs() const;
	void balanceTreasuries() const;
	void foundUniversities(Country& country, // Part of buildBuildings, public for its tests.
		 const std::map<std::string, Building>& countryBuildings,
		 const std::map<std::string, std::shared_ptr<Sector>>& sectors) const;
	void investCapital(const std::map<std::string, std::shared_ptr<Country>>& countries) const;
	void dropUnbuiltBuildings() const; // once nobody weighs them anymore
	// EU5 gold and prestige, for every country that came from EU5. Gold as years of income, prestige as a fading bonus.
	void inheritTreasuriesAndPrestige(const std::map<std::string, std::shared_ptr<Country>>& countries) const;

	[[nodiscard]] const auto& getCentralizedCountries() const { return centralizedCountries; }
	[[nodiscard]] BudgetProjection projectBudget(const Country& country) const;
	[[nodiscard]] static double calcWorkforceCap(double population, double workingAdultRatio, double maxEmploymentRatio);
	[[nodiscard]] static int getWealthTier(const Country& country); // 0 for low starting wealth, 3 for very high.

  private:
	static std::map<std::string, double> calcInvestorFractions(const std::map<std::string, OwnershipData>& buildingOwnershipMap, const Country& country);

	[[nodiscard]] double getBaseSubStateWeight(const std::shared_ptr<SubState>& subState, Configuration::ECONOMY economyType) const;
	[[nodiscard]] double calcIndustryFactor(const Country& country, double civFactor) const;
	[[nodiscard]] double getDensityFactor(double perCapitaDev) const;
	[[nodiscard]] std::string pickBureaucracyPM(const Country& country) const;
	[[nodiscard]] double calculateTerrainMultiplier(const std::shared_ptr<SubState>& subState) const;
	[[nodiscard]] double calculateStateTraitMultiplier(const std::shared_ptr<SubState>& subState) const;

	// What a country can actually run, and how many people that takes.
	[[nodiscard]] std::map<std::string, std::tuple<int, double>> estimateBasicPMs(const Country& country) const;
	[[nodiscard]] std::map<std::string, Building> filterBuildingsForCountry(const Country& country,
		 const std::map<std::string, std::tuple<int, double>>& basicPMs) const;
	[[nodiscard]] std::optional<std::string> pickBasicPM(const Country& country, const std::string& PMGroupName) const;
	[[nodiscard]] bool isPMLegal(const Country& country, const std::string& PMName) const;
	[[nodiscard]] std::map<std::string, std::tuple<int, double>> pinPM(std::map<std::string, std::tuple<int, double>> estimatedPMs,
		 const std::string& PMName) const;
	[[nodiscard]] double calcWorkersPerLevel(const Building& building, const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const;
	void capWorkforce(const Country& country, const Vic3DefinesLoader& defines) const;

	// The treasury.
	[[nodiscard]] double calcIncome(const Country& country) const;
	[[nodiscard]] double calcLevelCost(const Building& building, const Country& country) const; // GBP a week for one level.
	[[nodiscard]] int getTrimPriority(const Building& building) const;								  // lower loses its levels first.
	[[nodiscard]] std::pair<std::shared_ptr<Building>, std::shared_ptr<SubState>> findTrimVictim(const Country& country) const;

	void establishBureaucracy(const Country& country,
		 const std::map<std::string, Building>& countryBuildings,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
		 const Vic3DefinesLoader& defines) const;
	void hardcodePorts(const Country& country,
		 const std::map<std::string, Building>& countryBuildings,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const;
	[[nodiscard]] std::string pickPortPM(const Country& country,
		 Building& port,
		 const SubState& subState,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const;
	[[nodiscard]] std::vector<std::pair<double, std::shared_ptr<SubState>>> findSchools(const Country& country) const;
	void integrateHardcodedBuildings(const Country& country,
		 double defaultRatio,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, PopType>& popTypes,
		 MarketTracker& market) const;

	[[nodiscard]] std::vector<std::shared_ptr<SubState>> prepareSubStatesByBudget(const std::shared_ptr<Country>& country,
		 const std::map<std::string, Building>& countryBuildings,
		 const std::map<std::string, Law>& lawsMap) const;
	[[nodiscard]] bool negotiateBuilding(const std::shared_ptr<SubState>& subState,
		 const std::map<std::string, std::shared_ptr<Sector>>& sectors,
		 const std::map<std::string, Law>& lawsMap,
		 const std::vector<std::shared_ptr<SubState>>& subStates,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
		 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
		 double defaultRatio,
		 MarketTracker& marketTracker) const;
	[[nodiscard]] int runNegotiations(const std::shared_ptr<Country>& country,
		 std::vector<std::shared_ptr<SubState>>& subStatesByBudget,
		 const std::map<std::string, Law>& lawsMap,
		 const std::map<std::string, mappers::CultureDef>& cultures,
		 const std::map<std::string, mappers::ReligionDef>& religions,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
		 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
		 const Vic3DefinesLoader& defines,
		 MarketTracker& market) const;
	[[nodiscard]] std::shared_ptr<Building> pickFavoriteBuilding(const SubState& subState,
		 const Sector& biggestSector,
		 const std::map<std::string, std::shared_ptr<Sector>>& sectors) const;
	[[nodiscard]] static std::shared_ptr<Sector> getSectorWithMostBudget(const std::map<std::string, std::shared_ptr<Sector>>& sectors);
	void buildBuilding(const std::shared_ptr<Building>& building,
		 const std::shared_ptr<SubState>& subState,
		 const std::shared_ptr<Sector>& sector,
		 const std::map<std::string, Law>& lawsMap,
		 const std::vector<std::shared_ptr<SubState>>& subStates,
		 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
		 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
		 double defaultRatio,
		 MarketTracker& marketTracker) const;
	void removeSubStateIfFinished(std::vector<std::shared_ptr<SubState>>& subStates,
		 const std::vector<std::shared_ptr<SubState>>::iterator& subState,
		 const std::map<std::string, Law>& lawsMap) const;

	[[nodiscard]] static std::map<std::string, int> apportionInvestors(int levels,
		 const std::map<std::string, double>& investorWeights,
		 std::map<std::string, double>& investorIOUs);
	[[nodiscard]] std::map<std::string, std::map<std::string, double>> estimateInvestorBuildings(const Country& country) const;
	// One country's overlord and the rounding debts of apportioning, carried from building to building while its pops buy shares.
	struct InvestmentLedger
	{
		std::string overlordTag;
		std::string overlordCapital;
		std::map<std::string, double> investorIOUs;
		std::map<std::string, double> capitalIOUs;
		std::map<std::string, double> overlordIOUs;
	};
	// Nothing for a building without ownership rules, else the levels invested.
	[[nodiscard]] std::optional<int> investInBuilding(const Country& country, const SubState& subState, Building& building, InvestmentLedger& ledger) const;
	[[nodiscard]] static int investInLevels(const Country& country,
		 const SubState& subState,
		 Building& building,
		 const std::string& type,
		 int levels,
		 const OwnershipData& ownership,
		 InvestmentLedger& ledger);

	void loadTerrainModifierMatrices(const std::filesystem::path& filePath = "");
	void loadStateTraits(const commonItems::ModFilesystem& modFS);
	void loadBuildingInformation(const commonItems::ModFilesystem& modFS);
	void loadBuildingMappings(const std::filesystem::path& filePath = "");
	void loadPMMappings(const std::filesystem::path& filePath = "");
	void loadEconDefines(const std::filesystem::path& filePath = "");
	void loadNationalBudgets(const std::filesystem::path& filePath = "");
	void loadOwnerships(const std::filesystem::path& filePath = "");
	void loadTechMap(const commonItems::ModFilesystem& modFS);
	void loadDemand(const commonItems::ModFilesystem& modFS);
	void loadPopTypes(const commonItems::ModFilesystem& modFS);

	std::vector<std::shared_ptr<Country>> centralizedCountries;

	EconDefinesLoader econDefines;
	NationalBudgetLoader nationalBudgets;
	mappers::ProductionMethodMapper PMMapper;
	OwnershipLoader ownershipLoader;

	TechLoader techMap;

	std::map<std::string, StateModifier> stateTraits;
	std::map<std::string, double> stateTerrainModifiers;
	std::map<std::string, std::map<std::string, double>> buildingTerrainModifiers;

	mappers::BuildingMapper buildingMapper;
	std::map<std::string, Building> buildings;
	BuildingGroups buildingGroups;
	std::map<std::string, ProductionMethod> PMs;
	std::map<std::string, ProductionMethodGroup> PMGroups;

	DemandLoader demand;
	PopTypeLoader popTypeLoader;
};
} // namespace V3


#endif // ECONOMY_MANAGER_H
