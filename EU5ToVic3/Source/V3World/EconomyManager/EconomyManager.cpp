#include "EconomyManager.h"
#include "Building/Building.h"
#include "Building/BuildingGroups.h"
#include "Building/BuildingResources.h"
#include "Building/ProductionMethods/ProductionMethod.h"
#include "Building/ProductionMethods/ProductionMethodGroup.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/StateModifier.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/BuildingLoader/BuildingGroupLoader.h"
#include "Loaders/BuildingLoader/BuildingLoader.h"
#include "Loaders/BuildingLoader/ProductionMethodLoader/ProductionMethodGroupLoader.h"
#include "Loaders/BuildingLoader/ProductionMethodLoader/ProductionMethodLoader.h"
#include "Loaders/DefinesLoader/EconDefinesLoader.h"
#include "Loaders/StateModifierLoader/StateModifierLoader.h"
#include "Loaders/TerrainLoader/TerrainModifierLoader.h"
#include "Log.h"
#include "Packet.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/LandSettler.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <queue>
#include <ranges>

namespace
{
// Vic3 pays wages per POP_SIZE_PACKAGE employees.
constexpr double POP_SIZE_PACKAGE = 10000.0;
} // namespace

void V3::EconomyManager::loadCentralizedStates(const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	Log(LogLevel::Info) << "-> Loading Centralized Countries for Economy Application.";
	for (const auto& country: std::views::values(countries))
	{
		if (!country)
			continue;
		if (country->getProcessedData().type == "decentralized")
			continue;
		if (country->getSubStates().empty())
			continue;
		if (!country->getSourceCountry())
			continue;
		if (country->getPopCount() <= 0)
			continue;

		centralizedCountries.push_back(country);
	}
	Log(LogLevel::Info) << "<> Loaded " << centralizedCountries.size() << " Centralized Countries.";
}

void V3::EconomyManager::loadMappersAndConfigs(const commonItems::ModFilesystem& modFS, const std::filesystem::path& filePath)
{
	// If anything else ends up needing these, pass them in from World instead of loading direct in Econ

	loadTerrainModifierMatrices(filePath);
	loadStateTraits(modFS);
	loadBuildingInformation(modFS);
	loadBuildingMappings(filePath);
	loadPMMappings(filePath);
	loadEconDefines(filePath);
	loadNationalBudgets(filePath);
	loadOwnerships(filePath);
	loadTechMap(modFS);
	loadDemand(modFS);
	loadPopTypes(modFS);
}

void V3::EconomyManager::settleLandless(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const std::map<std::string, Law>& lawsMap,
	 const Vic3DefinesLoader& defines,
	 const bool resettle) const
{
	Log(LogLevel::Info) << "-> Finding land for the landless.";
	if (!buildings.contains("building_manor_house"))
		return; // buildBuildings complains about it.
	const MarketTracker market(demand.getGoodsMap(), buildings.at("building_manor_house").getPMGroups(), PMGroups, PMs);

	double moved = 0;
	double landless = 0;
	for (const auto& country: countries | std::views::values)
	{
		if (!country || country->getPopCount() <= 0)
			continue;
		const auto basicPMs = estimateBasicPMs(*country);
		const auto womenJobRate = Market::calcAddedWorkingPopFraction(country->getProcessedData().laws, lawsMap);
		std::vector<std::pair<std::shared_ptr<SubState>, double>> landCapacities;
		for (const auto& subState: country->getSubStates())
			landCapacities.emplace_back(subState,
				 market.calcLandCapacity(*subState,
					  defines.getWorkingAdultRatioBase(),
					  womenJobRate,
					  basicPMs,
					  PMs,
					  PMGroups,
					  popTypeLoader.getPopTypes(),
					  buildings));

		LandSettler::Settlement settlement;
		if (resettle)
			settlement = LandSettler::settle(landCapacities);
		else
			settlement.landless = LandSettler::countLandless(landCapacities);
		country->setLandlessShare(settlement.landless / country->getPopCount());
		moved += settlement.moved;
		landless += settlement.landless;
		if (settlement.moved > 0 || settlement.landless > 0)
			Log(LogLevel::Debug) << std::fixed << std::setprecision(0) << country->getTag() << " of " << country->getPopCount() << " people resettles "
										<< settlement.moved << ", " << settlement.landless << " remain landless.";
	}
	Log(LogLevel::Info) << std::fixed << std::setprecision(0) << "<> " << moved << " people moved to free land, " << landless << " found none.";
}

void V3::EconomyManager::establishBureaucracy(const Country& country,
	 const std::map<std::string, Building>& countryBuildings,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
	 const Vic3DefinesLoader& defines) const
{
	// No tech, or nothing legal to run it with? No administration.
	const auto& govAdminIter = countryBuildings.find("building_government_administration");
	if (govAdminIter == countryBuildings.end())
		return;
	auto govAdmin = govAdminIter->second;

	// Use the PM with the most generation available (up to the cap in production_method_rules.txt), and count its clerks and wages,
	// not those of the simplest one.
	int PMGeneration = 35;
	const auto& PMName = pickBureaucracyPM(country);
	if (PMs.contains(PMName) && PMs.at(PMName).getBureaucracy() > 0)
	{
		PMGeneration = PMs.at(PMName).getBureaucracy();
		govAdmin.addPM(PMName);
		govAdmin.setWorkersPerLevel(calcWorkersPerLevel(govAdmin, pinPM(estimatedPMs, PMName)));
		govAdmin.setUpkeepPerLevel(calcLevelCost(govAdmin, country));
	}

	// The target is the need and no more: a surplus is clerks on the payroll doing nothing.
	// Nor do we hire clerks the treasury can't pay. A bureaucracy deficit hurts, a bankrupt state hurts a lot more.
	double target = country.calculateBureaucracyTarget(lawsMap, defines);
	if (govAdmin.getUpkeepPerLevel() > 0)
		target = std::min(target, std::floor(std::max(0.0, country.getTreasuryHeadroom()) / govAdmin.getUpkeepPerLevel()) * PMGeneration);
	country.distributeGovAdmins(target, PMGeneration, techMap.getTechs(), govAdmin);
}

void V3::EconomyManager::hardcodePorts(const Country& country,
	 const std::map<std::string, Building>& countryBuildings,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const
{
	// Only the port sites ClayManager picked, one per landmass, not every coastal state.
	const auto& portIter = countryBuildings.find("building_port");
	for (const auto& subState: country.getSubStates())
	{
		if (!subState->isPortSite())
			continue;
		if (portIter == countryBuildings.end())
		{
			Log(LogLevel::Warning) << country.getTag() << " can't run a port in " << subState->getHomeStateName() << ". No production method fits its laws.";
			return;
		}

		auto port = std::make_shared<Building>(portIter->second);
		const auto portPM = pickPortPM(country, *port, *subState, estimatedPMs);
		if (!portPM.empty())
			port->addPM(portPM);

		port->setLevel(1);
		subState->addBuilding(port);
		subState->addEmployment(port->getWorkersPerLevel());
		if (subState->getEmployment() > subState->getWorkforceCap())
			Log(LogLevel::Debug) << country.getTag() << "'s only port site in " << subState->getHomeStateName() << " is short of dock workers.";
	}
}

std::string V3::EconomyManager::pickPortPM(const Country& country,
	 Building& port,
	 const SubState& subState,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const
{
	// A basic port runs the convoys a market needs overseas. Where there aren't enough people to staff one, an anchorage at
	// least connects the place, with a tenth of the dock workers.
	std::string portPM;
	if (PMs.contains("pm_basic_port") && isPMLegal(country, "pm_basic_port"))
	{
		const auto workers = calcWorkersPerLevel(port, pinPM(estimatedPMs, "pm_basic_port"));
		if (workers <= subState.getAvailableWorkforce())
		{
			portPM = "pm_basic_port";
			port.setWorkersPerLevel(workers);
		}
	}
	if (portPM.empty())
	{
		for (const auto& PMGroupName: port.getPMGroups())
		{
			const auto& groupPMs = PMGroups.at(PMGroupName).getPMs();
			if (std::ranges::find(groupPMs, "pm_basic_port") == groupPMs.end())
				continue;
			if (const auto& basicPM = pickBasicPM(country, PMGroupName); basicPM)
			{
				portPM = *basicPM;
				port.setWorkersPerLevel(calcWorkersPerLevel(port, pinPM(estimatedPMs, portPM)));
			}
		}
	}
	return portPM;
}

void V3::EconomyManager::foundUniversities(Country& country,
	 const std::map<std::string, Building>& countryBuildings,
	 const std::map<std::string, std::shared_ptr<Sector>>& sectors) const
{
	// Vanilla 1836 has 74 university levels in 42 states, one or two in most. Negotiation never got near that: the scholarly sector is a
	// sliver of the budget and art academies took it. So universities are founded where EU5 kept its schools, like ports, before anything
	// else is built, one level for every schools_per_university levels of them, at most max_universities_per_state a state. The scholarly
	// sector pays the construction, the treasury the upkeep.
	const auto& universityIter = countryBuildings.find("building_university");
	if (universityIter == countryBuildings.end())
		return;
	std::shared_ptr<Sector> sector;
	if (const auto& sectorName = nationalBudgets.getSectorName("building_university"); sectorName && sectors.contains(*sectorName))
		sector = sectors.at(*sectorName);

	for (const auto& [levels, subState]: findSchools(country))
	{
		const int wanted = std::min(static_cast<int>(levels / econDefines.getSchoolsPerUniversity()), econDefines.getMaxUniversitiesPerState());
		Log(LogLevel::Debug) << country.getTag() << " has " << levels << " levels of schools in " << subState->getHomeStateName() << ", " << wanted
									<< " universities.";
		if (wanted <= 0)
			continue;
		auto university = std::make_shared<Building>(universityIter->second);
		int founded = 0;
		while (founded < wanted && university->getWorkersPerLevel() <= subState->getAvailableWorkforce() &&
				 university->getUpkeepPerLevel() <= country.getTreasuryHeadroom())
		{
			++founded;
			subState->addEmployment(university->getWorkersPerLevel());
			country.spendTreasury(university->getUpkeepPerLevel());
			subState->spendCPBudget(university->getConstructionCost());
			if (sector)
				sector->spendCP(university->getConstructionCost());
		}
		if (founded == 0)
			continue;
		university->setLevel(founded);
		subState->addBuilding(university);
	}
}

std::vector<std::pair<double, std::shared_ptr<V3::SubState>>> V3::EconomyManager::findSchools(const Country& country) const
{
	std::vector<std::pair<double, std::shared_ptr<SubState>>> schools;
	for (const auto& subState: country.getSubStates())
	{
		double levels = 0;
		for (const auto& [sourceData, dataWeight]: subState->getSourceProvinceData())
			for (const auto& [eu5Building, buildingLevels]: sourceData.buildingLevels)
				if (buildingMapper.getVic3Buildings(eu5Building).contains("building_university"))
					levels += dataWeight * std::max(buildingLevels, 1);
		if (levels > 0)
			schools.emplace_back(levels, subState);
	}
	// The best schools first, while there are people and money left.
	std::ranges::sort(schools, [](const auto& lhs, const auto& rhs) {
		return lhs.first > rhs.first;
	});
	return schools;
}

void V3::EconomyManager::integrateHardcodedBuildings(const Country& country,
	 const double defaultRatio,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, PopType>& popTypes,
	 MarketTracker& market) const
{
	for (const auto& subState: country.getSubStates())
	{
		for (const auto& building_ref: subState->getBuildings())
		{
			const auto& building = *building_ref;
			if (building.getLevel() <= 0)
				continue;

			market.integrateBuilding(building,
				 building.getLevel(),
				 defaultRatio,
				 estimatedPMs,
				 PMGroups,
				 PMs,
				 buildingGroups,
				 {}, // All currently hardcoded buildings do not use ownership.
				 lawsMap,
				 techMap.getTechs(),
				 stateTraits,
				 popTypes,
				 buildings,
				 subState);
		}
	}
}

void V3::EconomyManager::assignCountryCPBudgets(const PoliticalManager& politicalManager, const Configuration::ECONOMY economyType) const
{
	Log(LogLevel::Info) << "-> Assigning CP Budgets to Countries.";

	// Construction points are handed out per person: the global pool is meant for reference_population people of a vanilla-like world, so
	// a world of fewer people gets less of it. Then each country gets its share scaled by how civilized, how productive and how wealthy
	// it is. A 1337 world ends up with a lot less built than 1836, and it should - nobody there could staff or pay for it.
	const auto centralizedPopulation = static_cast<double>(PoliticalManager::getCountriesPopCount(centralizedCountries));
	if (centralizedPopulation <= 0)
		return;
	double cpPerCapita = econDefines.getGlobalCP() / centralizedPopulation;
	if (econDefines.getReferencePopulation() > 0)
		cpPerCapita = econDefines.getGlobalCP() / econDefines.getReferencePopulation();

	Log(LogLevel::Info) << std::fixed << std::setprecision(0) << "<> The world is " << centralizedPopulation / politicalManager.getWorldPopCount() * 100
							  << "% centralized by population.";

	double totalCP = 0;
	std::vector<double> perCapitaDevs;
	for (const auto& country: centralizedCountries)
	{
		// How industrial a country is: its westernization, or how built-up it is for its people.
		double civFactor = std::clamp(country->getProcessedData().civLevel / 100.0, 0.1, 1.0);
		if (economyType != Configuration::ECONOMY::CivLevel)
		{
			const auto people = economyType == Configuration::ECONOMY::DevPopVanilla ? country->getVanillaPopCount() : country->getPopCount();
			if (people <= 0)
				continue;
			country->setPerCapitaDev(country->getTotalDev() / people);
			perCapitaDevs.emplace_back(country->getProcessedData().perCapitaDev);
			civFactor = getDensityFactor(country->getProcessedData().perCapitaDev);
		}
		const double weight = country->getPopCount() * calcIndustryFactor(*country, civFactor);

		country->setIndustryWeight(weight);
		country->setCPBudget(static_cast<int>(std::round(cpPerCapita * weight)));
		totalCP += country->getCPBudget();
		// For tuning global_construction_points in econ_defines.txt.
		Log(LogLevel::Debug) << std::fixed << std::setprecision(2) << country->getTag() << " gets " << country->getCPBudget() << " CP for "
									<< country->getPopCount() << " people: civilization " << civFactor << ", production tech percentile "
									<< country->getProcessedData().productionTechPercentile << ", wealth tier " << getWealthTier(*country) << ".";
	}
	if (!perCapitaDevs.empty())
	{
		// For tuning min_dev_per_pop and max_dev_per_pop in econ_defines.txt.
		std::ranges::sort(perCapitaDevs);
		Log(LogLevel::Info) << std::scientific << std::setprecision(2) << "<> Development per person runs from " << perCapitaDevs.front() << " through "
								  << perCapitaDevs[perCapitaDevs.size() / 2] << " (median) to " << perCapitaDevs.back() << ".";
	}
	Log(LogLevel::Info) << std::fixed << std::setprecision(0) << "<> The world has " << totalCP << " CP to spend on industry.";
}

double V3::EconomyManager::calcIndustryFactor(const Country& country, const double civFactor) const
{
	// Percentiles run 0 to 100. Knowing nothing still leaves a sixth, people build with what they have.
	const double techFactor = (std::clamp(country.getProcessedData().productionTechPercentile / 100.0, 0.0, 1.0) + 0.2) / 1.2;
	const double wealthFactor = 1 + econDefines.getWealthTaxStep() * getWealthTier(country);
	return civFactor * techFactor * wealthFactor;
}

void V3::EconomyManager::assignSubStateCPBudgets(const Configuration::ECONOMY economyType) const
{
	Log(LogLevel::Info) << "-> Distributing Economy Budgets to Substates.";
	auto counter = 0;
	// Distribute CP budget from a country to its substates
	for (const auto& country: centralizedCountries)
	{
		double totalIndustryWeight = 0.0; // accumulate
		for (const auto& subState: country->getSubStates())
		{
			if (!subState)
				continue;
			if (subState->getProvinces().empty())
				continue;

			const double base = getBaseSubStateWeight(subState, economyType);

			// Adjust for terrain, incorporation status & state traits
			const double terrainMultiplier = calculateTerrainMultiplier(subState);
			const double stateTraitMultiplier = calculateStateTraitMultiplier(subState);
			const double incorporatedMultiplier = subState->isIncorporated() ? 0.0 : econDefines.getIncorporatedModifier();

			subState->setIndustryWeight(std::max(0.0, base * (1 + terrainMultiplier + stateTraitMultiplier + incorporatedMultiplier)));
			totalIndustryWeight += subState->getIndustryWeight();
		}
		if (totalIndustryWeight <= 0)
			continue;

		// Now back through substates, give each a percentage of country's budget based on percent of total industry score
		for (const auto& subState: country->getSubStates())
		{
			const double stateBudget = country->getCPBudget() * subState->getIndustryWeight() / totalIndustryWeight;
			subState->setCPBudget(static_cast<int>(std::round(stateBudget)));
			subState->setOriginalCPBudget(subState->getCPBudget());
			++counter;
		}
	}
	Log(LogLevel::Info) << "<> Primed " << counter << " Substates for construction.";
}

void V3::EconomyManager::balanceNationalBudgets() const
{
	Log(LogLevel::Info) << "-> Balancing Sub-National Budgets into Industry Sectors.";
	for (const auto& country: centralizedCountries)
	{
		double totalWeight = 0;

		for (const auto& blueprint: nationalBudgets.getSectorBlueprints())
		{
			const auto sector = std::make_shared<Sector>(blueprint, *country);
			country->addSector(blueprint.getName(), sector);
			totalWeight += sector->getWeight();
		}
		if (totalWeight <= 0)
			continue;

		for (const auto& sector: country->getProcessedData().industrySectors | std::views::values)
		{
			sector->calculateBudget(totalWeight, country->getCPBudget());
		}
	}
	Log(LogLevel::Info) << "<> Industry Sectors Primed.";
}

void V3::EconomyManager::buildBuildings(const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const Vic3DefinesLoader& defines) const
{
	Log(LogLevel::Info) << "-> Building buildings.";
	if (!buildings.contains("building_manor_house"))
	{
		Log(LogLevel::Error) << "No building definition found for: building_manor_house. We can't estimate markets without it, so nothing gets built.";
		return;
	}
	auto counter = 0;

	// The great negotiation
	// 1. The substate w/ the most CP asks to build its highest scoring building
	// 2. The country checks if the sector that building belongs to has enough CP for at least 1 building
	// 2b. If not, the substate moves on to the next highest scoring building until it exhausts its list.
	// 2c. If a substate exhausts its building list without matching with a country's sector, it gets to ignore the country budget.
	// 2d. The CP then comes out of the country's biggest sector
	// 3. The state then builds as many buildings of that kind as it can, limited by capacity, workforce, packet size and sector CP
	// 3b. capacity is RGO/arable land capacity, or can be law/tech based.
	// 3c. packet size is based on the mean amount of CP states have left to build and is configurable
	// 4. If a substate ends up with less CP than the cost for any possible valid building, they relinquish it to the next sector/substate

	MarketTracker market(demand.getGoodsMap(), buildings.at("building_manor_house").getPMGroups(), PMGroups, PMs);

	for (const auto& country: centralizedCountries)
	{
		// A country with a port to run needs to know how to run it.
		if (std::ranges::any_of(country->getSubStates(), [](const auto& subState) {
				 return subState->isPortSite();
			 }))
			country->addTech("navigation");

		// Make estimates from country data.
		const auto& sectors = country->getProcessedData().industrySectors;
		const auto& estimatedPMs = PMMapper.estimatePMs(*country, PMs, PMGroups, buildings);
		const auto& estimatedOwnershipFracs = estimateInvestorBuildings(*country);
		const auto& basicPMs = estimateBasicPMs(*country);
		const auto& countryBuildings = filterBuildingsForCountry(*country, basicPMs);
		capWorkforce(*country, defines);

		// Initialize the market in a no-buildings state.
		market.resetMarket();
		market.loadPeasants(*country,
			 defines.getWorkingAdultRatioBase(),
			 lawsMap,
			 estimatedPMs,
			 PMs,
			 PMGroups,
			 popTypeLoader.getPopTypes(),
			 buildings,
			 buildingGroups,
			 stateTraits);
		market.loadCultures(country->getCultureBreakdown());

		// Initialize hardcoded buildings needed for balance. They come first, and they eat into the workforce and treasury first.
		country->setTreasuryHeadroom(calcIncome(*country) * (1 - econDefines.getBudgetMargin()));
		establishBureaucracy(*country, countryBuildings, lawsMap, basicPMs, defines);
		hardcodePorts(*country, countryBuildings, basicPMs);
		foundUniversities(*country, countryBuildings, sectors);
		country->setTreasuryHeadroom(calcIncome(*country) * (1 - econDefines.getBudgetMargin()) - projectBudget(*country).expenses);
		integrateHardcodedBuildings(*country, defines.getWorkingAdultRatioBase(), estimatedPMs, lawsMap, popTypeLoader.getPopTypes(), market);

		auto subStatesByBudget = prepareSubStatesByBudget(country, countryBuildings, lawsMap);
		counter += runNegotiations(country, subStatesByBudget, lawsMap, cultures, religions, estimatedPMs, estimatedOwnershipFracs, defines, market);
	}
	Log(LogLevel::Info) << "<> Built " << counter << " buildings world-wide.";
}

int V3::EconomyManager::runNegotiations(const std::shared_ptr<Country>& country,
	 std::vector<std::shared_ptr<SubState>>& subStatesByBudget,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
	 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
	 const Vic3DefinesLoader& defines,
	 MarketTracker& market) const
{
	auto counter = 0;
	const auto& sectors = country->getProcessedData().industrySectors;

	// Until no substate can build.
	while (!subStatesByBudget.empty())
	{
		// Update the pop's demand.
		market.updatePopNeeds(*country, defines, demand, country->getProcessedData().laws, popTypeLoader.getPopTypes(), cultures, religions, lawsMap);

		// Enter negotiation.
		// Pick the substate with the most budget.
		const bool built = negotiateBuilding(subStatesByBudget[0],
			 sectors,
			 lawsMap,
			 subStatesByBudget,
			 estimatedPMs,
			 estimatedOwnershipFracs,
			 defines.getWorkingAdultRatioBase(),
			 market);
		if (built)
			++counter;
		else
		{
			// Nothing it may build: it leaves the table and hands its budget to the next in line, as finished substates do.
			if (subStatesByBudget.size() >= 2)
				subStatesByBudget[1]->spendCPBudget(-subStatesByBudget[0]->getCPBudget());
			subStatesByBudget.erase(subStatesByBudget.begin());
			if (subStatesByBudget.empty())
				break;
		}

		// A Building has now been built, process for next round.
		std::ranges::sort(subStatesByBudget, SubState::greaterBudget);
		removeSubStateIfFinished(subStatesByBudget, subStatesByBudget.end() - 1, lawsMap);
	}
	return counter;
}

std::map<std::string, std::tuple<int, double>> V3::EconomyManager::estimateBasicPMs(const Country& country) const
{
	// Every group running its most basic legal PM, as setPMs will have it. We count heads with these, not with the market's
	// estimates, which may assume a first PM our laws forbid.
	std::map<std::string, std::tuple<int, double>> basicPMs;
	for (const auto& [PMGroupName, PMGroup]: PMGroups)
		if (const auto& basicPM = pickBasicPM(country, PMGroupName); basicPM)
		{
			const auto& groupPMs = PMGroup.getPMs();
			basicPMs.emplace(PMGroupName, std::make_tuple(static_cast<int>(std::distance(groupPMs.begin(), std::ranges::find(groupPMs, *basicPM))), 1.0));
		}
	return basicPMs;
}

std::map<std::string, V3::Building> V3::EconomyManager::filterBuildingsForCountry(const Country& country,
	 const std::map<std::string, std::tuple<int, double>>& basicPMs) const
{
	// The building's own tech is not enough: its factories would start with methods the country can't legally or technically use.
	// We want a legal PM in every group, or the building isn't ours to build.
	std::map<std::string, Building> countryBuildings;
	for (const auto& [buildingName, building]: buildings)
	{
		if (!country.hasAnyOfTech(building.getUnlockingTechs()))
			continue;

		const bool runnable = std::ranges::all_of(building.getPMGroups(), [this, &country](const std::string& PMGroupName) {
			if (!PMGroups.contains(PMGroupName))
				return false;
			// Every PM of the group must be known, or estimates downstream would trip over it.
			if (!std::ranges::all_of(PMGroups.at(PMGroupName).getPMs(), [this](const std::string& PM) {
					 return PMs.contains(PM);
				 }))
				return false;
			return pickBasicPM(country, PMGroupName).has_value();
		});
		if (!runnable)
			continue;

		auto countryBuilding = building;
		countryBuilding.setWorkersPerLevel(calcWorkersPerLevel(building, basicPMs));
		if (buildingGroups.isGovernmentFunded(building.getBuildingGroup()))
			countryBuilding.setUpkeepPerLevel(calcLevelCost(building, country));
		countryBuildings.emplace(buildingName, countryBuilding);
	}
	return countryBuildings;
}

std::optional<std::string> V3::EconomyManager::pickBasicPM(const Country& country, const std::string& PMGroupName) const
{
	// The first PM of a group is its most basic one. We take the first one we have the techs and laws for.
	const auto& PMGroupIter = PMGroups.find(PMGroupName);
	if (PMGroupIter == PMGroups.end())
		return std::nullopt;

	for (const auto& PMName: PMGroupIter->second.getPMs())
		if (isPMLegal(country, PMName))
			return PMName;
	return std::nullopt;
}

bool V3::EconomyManager::isPMLegal(const Country& country, const std::string& PMName) const
{
	const auto& PMIter = PMs.find(PMName);
	if (PMIter == PMs.end())
		return false;
	const auto& PM = PMIter->second;
	return country.hasAnyOfTech(PM.getUnlockingTechs()) && country.hasAnyOfLawUnlocking(PM.getUnlockingLaws()) &&
			 !country.hasAnyOfLawBlocking(PM.getBlockingLaws());
}

std::map<std::string, std::tuple<int, double>> V3::EconomyManager::pinPM(std::map<std::string, std::tuple<int, double>> estimatedPMs,
	 const std::string& PMName) const
{
	// Estimates, with every group holding this PM running it, all of it.
	for (const auto& [PMGroupName, PMGroup]: PMGroups)
		if (const auto& match = std::ranges::find(PMGroup.getPMs(), PMName); match != PMGroup.getPMs().end())
			estimatedPMs[PMGroupName] = {static_cast<int>(std::distance(PMGroup.getPMs().begin(), match)), 1.0};
	return estimatedPMs;
}

double V3::EconomyManager::calcWorkersPerLevel(const Building& building, const std::map<std::string, std::tuple<int, double>>& estimatedPMs) const
{
	BuildingResources resources;
	resources.evaluateResources(building.getPMGroups(), estimatedPMs, PMs, PMGroups);
	const auto& jobs = std::views::values(resources.getJobs());
	double workers = std::accumulate(jobs.begin(), jobs.end(), 0.0);

	// Urban buildings grow urban centers, and those want shopkeepers and clerks of their own.
	if (const auto urbanization = buildingGroups.getUrbanization(building.getBuildingGroup()); urbanization > 0 && buildings.contains("building_urban_center"))
	{
		BuildingResources urbanResources;
		urbanResources.evaluateResources(buildings.at("building_urban_center").getPMGroups(), estimatedPMs, PMs, PMGroups);
		const auto& urbanJobs = std::views::values(urbanResources.getJobs());
		workers += urbanization / 100.0 * std::accumulate(urbanJobs.begin(), urbanJobs.end(), 0.0);
	}
	return workers;
}

double V3::EconomyManager::calcWorkforceCap(const double population, const double workingAdultRatio, const double maxEmploymentRatio)
{
	// Working adults as Vic3 counts them, before any women-in-workforce law adds more. Of those, only a share may work for us.
	return std::max(0.0, population * workingAdultRatio * maxEmploymentRatio);
}

void V3::EconomyManager::capWorkforce(const Country& country, const Vic3DefinesLoader& defines) const
{
	for (const auto& subState: country.getSubStates())
	{
		// Substates imported from vanilla keep vanilla's buildings and we don't add to them.
		if (!subState->getVanillaBuildingElements().empty())
		{
			subState->setWorkforceCap(0);
			continue;
		}
		subState->setWorkforceCap(
			 calcWorkforceCap(subState->getSubStatePops().getPopCount(), defines.getWorkingAdultRatioBase(), econDefines.getMaxEmploymentRatio()));
	}
}

double V3::EconomyManager::getBaseSubStateWeight(const std::shared_ptr<SubState>& subState, const Configuration::ECONOMY economyType) const
{
	// EU5 development is the best measure of how built-up a place is. Substates without any (vanilla imports, broken saves) fall
	// back to their people, at roughly the same scale - an EU5 location of 5000 people runs about 5 development.
	const auto dev = subState->getTotalDev();
	if (dev <= 0)
		return subState->getSubStatePops().getPopCount() / 1000.0;
	if (economyType == Configuration::ECONOMY::CivLevel)
		return dev;

	// The per capita ways penalize development spread thin over many people.
	const auto people = economyType == Configuration::ECONOMY::DevPopVanilla ? subState->getVanillaPopCount() : subState->getSubStatePops().getPopCount();
	if (people <= 0)
		return dev;
	return dev * getDensityFactor(dev / people);
}

double V3::EconomyManager::getDensityFactor(const double perCapitaDev) const
{
	// Plot a line between min and max per capita dev. Return a factor between minFactor and 1 based on % position on that line.
	constexpr double minFactor = 0.3;
	const auto span = econDefines.getMaxDevPerPop() - econDefines.getMinDevPerPop();
	if (span <= 0)
		return 1;
	const auto p = (perCapitaDev - econDefines.getMinDevPerPop()) / span;
	if (p < 0)
		return minFactor;
	if (p > 1)
		return 1;
	return p + (1 - p) * minFactor;
}

std::string V3::EconomyManager::pickBureaucracyPM(const Country& country) const
{
	int generation = 0;
	std::string bestPMName = "pm_simple_organization";

	if (!PMGroups.contains("pmg_base_building_government_administration"))
	{
		Log(LogLevel::Error) << "pmg_base_building_government_administration: Not in loaded Production Method Groups";
		return bestPMName;
	}

	for (const auto& PMName: PMGroups.at("pmg_base_building_government_administration").getPMs())
	{
		if (!PMs.contains(PMName))
		{
			Log(LogLevel::Error) << PMName << ": Not in loaded Production Methods";
			return bestPMName;
		}

		const auto& PM = PMs.at(PMName);

		// Only use PMs we have unlocked
		if (!country.hasAnyOfTech(PM.getUnlockingTechs()))
		{
			continue;
		}

		// Update best if the PM has a higher bureaucracy value
		if (PM.getBureaucracy() > generation)
		{
			generation = PM.getBureaucracy();
			bestPMName = PM.getName();
		}

		// production_method_rules.txt may cap it: a conservative start runs mid-level administrations, not the most advanced ones.
		if (PMName == PMMapper.getAdministrationCap())
			break;
	}

	return bestPMName;
}

double V3::EconomyManager::calculateTerrainMultiplier(const std::shared_ptr<SubState>& subState) const
{
	const auto& country = subState->getOwner();
	double terrainMultiplier = 0;

	for (const auto& [terrain, frequency]: subState->getTerrainFrequencies())
	{
		if (!stateTerrainModifiers.contains(terrain))
		{
			if (terrain == "ocean" || terrain == "lake")
			{
				// Silently ignore oceans in Sahara. Yes, there are oceans in Sahara.
			}
			else
			{
				Log(LogLevel::Warning) << "Unrecognized terrain, " << terrain << ", in " << country->getTag() << "'s SubState "
											  << subState->getHomeState()->getName() << ". Ignoring.";
			}
			continue;
		}
		// 55% desert 45% plains state has a modifier that is 0.55*desert_modifer + 0.45*plains_modifier
		terrainMultiplier += stateTerrainModifiers.at(terrain) * frequency;
	}

	return terrainMultiplier;
}

double V3::EconomyManager::calculateStateTraitMultiplier(const std::shared_ptr<SubState>& subState) const
{
	double stateTraitMultiplier = 0;
	for (const auto& trait: subState->getHomeState()->getTraits())
	{
		if (!stateTraits.contains(trait))
		{
			Log(LogLevel::Warning) << "Unrecognized state trait in " << subState->getHomeState()->getName() << ". Ignoring.";
			continue;
		}
		const auto& stateTrait = stateTraits.at(trait);

		// Throughput bonuses to goods, buildings or whole building groups factor in
		const double goodsModifiers = stateTrait.getAllBonuses(stateTrait.getGoodsModifiersMap());
		const double buildingsModifiers = stateTrait.getAllBonuses(stateTrait.getBuildingModifiersMap());
		const double buildingGroupsModifiers = stateTrait.getAllBonuses(stateTrait.getBuildingGroupModifiersMap());

		// (20% goods bonus + -30% building bonus + 15% building group bonus) @ half strength = 2.5% Bonus = 0.025
		stateTraitMultiplier += (goodsModifiers + buildingsModifiers + buildingGroupsModifiers) * econDefines.getStateTraitStrength();
	}
	return stateTraitMultiplier;
}

void V3::EconomyManager::setPMs() const
{
	for (const auto& country: centralizedCountries)
	{
		PMMapper.applyRules(*country, PMs, PMGroups);

		// Gov Admin are special
		const auto& adminPMName = pickBureaucracyPM(*country);
		for (const auto& subState: country->getSubStates())
		{
			for (const auto& building: subState->getBuildings())
			{
				if (building->getName() == "building_government_administration")
					building->addPM(adminPMName);

				// Everything the rules didn't touch runs the most basic PM the country may legally run. We write these out explicitly,
				// so Vic3 never has to guess, and never guesses something we didn't check.
				for (const auto& PMGroupName: building->getPMGroups())
				{
					if (!PMGroups.contains(PMGroupName))
						continue;
					const auto& groupPMs = PMGroups.at(PMGroupName).getPMs();
					if (std::ranges::any_of(groupPMs, [&building](const std::string& PM) {
							 return building->getPMs().contains(PM);
						 }))
						continue;
					if (const auto& basicPM = pickBasicPM(*country, PMGroupName); basicPM)
						building->addPM(*basicPM);
				}
			}
		}
	}
}

int V3::EconomyManager::getWealthTier(const Country& country)
{
	const auto& effect = country.getProcessedData().wealthEffect;
	if (effect == "effect_starting_pop_wealth_very_high")
		return 3;
	if (effect == "effect_starting_pop_wealth_high")
		return 2;
	if (effect == "effect_starting_pop_wealth_medium")
		return 1;
	return 0;
}

double V3::EconomyManager::calcIncome(const Country& country) const
{
	// Taxes, simply. So many pounds a week per thousand people, a bit more where people are wealthy, half as much where they're not
	// incorporated. Calibrated on vanilla 1836 countries, see econ_defines.txt.
	const double wealthMultiplier = 1 + econDefines.getWealthTaxStep() * getWealthTier(country);
	double income = 0;
	for (const auto& subState: country.getSubStates())
	{
		const double incorporationFactor = subState->isIncorporated() ? 1.0 : econDefines.getUnincorporatedTaxFactor();
		income += subState->getSubStatePops().getPopCount() / 1000.0 * econDefines.getTaxPerThousand() * incorporationFactor;
	}
	return income * wealthMultiplier;
}

double V3::EconomyManager::calcLevelCost(const Building& building, const Country& country) const
{
	// One level's weekly wages and inputs, at base prices, with the PMs the building runs - or would run, the most basic legal ones.
	// Wages follow the country's wealth just as taxes do.
	double wages = 0;
	double goods = 0;
	for (const auto& PMGroupName: building.getPMGroups())
	{
		const auto& PMGroupIter = PMGroups.find(PMGroupName);
		if (PMGroupIter == PMGroups.end() || PMGroupIter->second.getPMs().empty())
			continue;

		// The PM it runs in this group, or the one it will run once we set PMs, or the group's default as a last resort.
		const auto& groupPMs = PMGroupIter->second.getPMs();
		auto PMName = pickBasicPM(country, PMGroupName).value_or(groupPMs.front());
		if (const auto& setPM = std::ranges::find_if(groupPMs,
				  [&building](const std::string& PM) {
					  return building.getPMs().contains(PM);
				  });
			 setPM != groupPMs.end())
			PMName = *setPM;

		const auto& PMIter = PMs.find(PMName);
		if (PMIter == PMs.end())
			continue;
		for (const auto& [job, amount]: PMIter->second.getEmployment())
		{
			double wageWeight = 1;
			if (const auto& popType = popTypeLoader.getPopTypes().find(job); popType != popTypeLoader.getPopTypes().end())
				wageWeight = popType->second.getWageWeight();
			wages += amount / POP_SIZE_PACKAGE * wageWeight * econDefines.getWeeklyWageRate();
		}
		for (const auto& [good, amount]: PMIter->second.getInputs())
			if (const auto& goodIter = demand.getGoodsMap().find(good); goodIter != demand.getGoodsMap().end())
				goods += amount * goodIter->second.getBasePrice();
	}
	return wages * (1 + econDefines.getWealthTaxStep() * getWealthTier(country)) + goods;
}

V3::BudgetProjection V3::EconomyManager::projectBudget(const Country& country) const
{
	// A static weekly projection of the treasury on day one, no markets, no trade, no debt:
	//   income = sum over substates of people / 1000 x tax_per_thousand x (1 or unincorporated_tax_factor), x (1 + wealth_tax_step x tier)
	//   expenses = sum over government funded buildings (bg_government, bg_military...) of levels x (wages + inputs) of one level,
	//              wages = employees / 10000 x wage_weight x weekly_wage_rate x (1 + wealth_tax_step x tier),
	//              inputs = goods x base price.
	// The numbers are in econ_defines.txt, calibrated on vanilla 1836. check_economy.py runs the same model on the output.
	// Private and national industry pays its own way, and its workers' taxes are left out - it can only make things better.
	BudgetProjection projection;
	projection.income = calcIncome(country);

	for (const auto& subState: country.getSubStates())
		for (const auto& building: subState->getBuildings())
		{
			if (building->getLevel() <= 0 || !buildingGroups.isGovernmentFunded(building->getBuildingGroup()))
				continue;
			projection.expenses += building->getLevel() * calcLevelCost(*building, country);
		}

	return projection;
}

int V3::EconomyManager::getTrimPriority(const Building& building) const
{
	// Who loses levels first when the treasury can't carry them. Soldiers first, then universities, then whatever else the
	// treasury pays for (construction), administration last.
	if (building.getName() == "building_government_administration")
		return 4;

	std::optional<std::string> group = building.getBuildingGroup();
	auto generation = 0;
	while (group && generation++ < 50) // 50 generations means a parent_group loop.
	{
		if (*group == "bg_military")
			return 1;
		if (*group == "bg_technology")
			return 2;
		group = buildingGroups.tryGetParentName(group);
	}
	return 3;
}

void V3::EconomyManager::inheritTreasuriesAndPrestige(const std::map<std::string, std::shared_ptr<Country>>& countries) const
{
	Log(LogLevel::Info) << "-> Inheriting EU5 treasuries and prestige.";

	const auto maxYears = std::max(0.0, econDefines.getMaxTreasuryYears());
	auto counter = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto& sourceCountry = country->getSourceCountry();
		if (!sourceCountry)
			continue;

		// Ducats don't buy pounds. What carries over is how long the country's net worth (gold and what it lent out, less its own loans
		// and bonds) would have kept it going: 300 ducats on 50 a month is half a year, and the Vic3 country gets half a year of its own
		// income. No income, no measure. Only lenders with a location of their own were handed back what they lent.
		const auto yearlyIncome = sourceCountry->getMonthlyGoldIncome() * 12;
		const auto netWorth = sourceCountry->getGold() + sourceCountry->getCredit() - sourceCountry->getDebt();
		if (yearlyIncome > 0 && std::isfinite(netWorth))
			country->setTreasuryYears(std::clamp(netWorth / yearlyIncome, -maxYears, maxYears));

		if (std::isfinite(sourceCountry->getPrestige()))
			country->setPrestige(std::clamp(sourceCountry->getPrestige(), -100.0, 100.0) * econDefines.getPrestigePerEU5Prestige());
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " countries inherited their coffers and standing.";
}

void V3::EconomyManager::balanceTreasuries() const
{
	Log(LogLevel::Info) << "-> Balancing treasuries.";

	auto trimmedLevels = 0;
	auto trimmedCountries = 0;
	auto bankrupt = 0;
	for (const auto& country: centralizedCountries)
	{
		auto projection = projectBudget(*country);
		const double allowed = projection.income * (1 - econDefines.getBudgetMargin()) + 0.001; // pennies of rounding don't cost a level.
		if (projection.expenses <= allowed)
			continue;

		auto countryTrimmed = 0;
		while (projection.expenses > allowed)
		{
			const auto [victim, victimSubState] = findTrimVictim(*country);
			if (!victim)
				break;

			victim->setLevel(victim->getLevel() - 1);
			victimSubState->addEmployment(-victim->getWorkersPerLevel());
			projection.expenses -= calcLevelCost(*victim, *country);
			++countryTrimmed;
		}

		trimmedLevels += countryTrimmed;
		++trimmedCountries;
		if (projection.expenses > allowed)
		{
			++bankrupt;
			Log(LogLevel::Warning) << country->getTag() << " can't pay for its government even with nothing left to cut: " << std::fixed << std::setprecision(1)
										  << projection.income << " income against " << projection.expenses << " expenses.";
		}
		else
		{
			Log(LogLevel::Debug) << country->getTag() << " cut " << countryTrimmed << " government levels to stay solvent.";
		}
	}

	Log(LogLevel::Info) << "<> Cut " << trimmedLevels << " government levels in " << trimmedCountries << " countries, " << bankrupt
							  << " still projecting a deficit.";
}

std::pair<std::shared_ptr<V3::Building>, std::shared_ptr<V3::SubState>> V3::EconomyManager::findTrimVictim(const Country& country) const
{
	// The cheapest-to-lose category goes first, its priciest level within it.
	std::shared_ptr<Building> victim;
	std::shared_ptr<SubState> victimSubState;
	for (const auto& subState: country.getSubStates())
		for (const auto& building: subState->getBuildings())
		{
			if (building->getLevel() <= 0 || !buildingGroups.isGovernmentFunded(building->getBuildingGroup()))
				continue;
			if (!victim || getTrimPriority(*building) < getTrimPriority(*victim) ||
				 (getTrimPriority(*building) == getTrimPriority(*victim) && calcLevelCost(*building, country) > calcLevelCost(*victim, country)))
			{
				victim = building;
				victimSubState = subState;
			}
		}
	return {victim, victimSubState};
}

std::vector<std::shared_ptr<V3::SubState>> V3::EconomyManager::prepareSubStatesByBudget(const std::shared_ptr<Country>& country,
	 const std::map<std::string, Building>& countryBuildings,
	 const std::map<std::string, Law>& lawsMap) const
{
	// Copy substate vector. We will be sorting this one and removing finished substates until it is empty
	auto subStatesByBudget(country->getSubStates());
	std::ranges::sort(subStatesByBudget, SubState::greaterBudget);

	// Only buildings some sector of the national budget pays for are up for negotiation. Ports, administrations and universities were
	// placed already, and whatever national_budget.txt leaves out (barracks, navies, trade centers) we leave to the player.
	std::map<std::string, Building> negotiableBuildings;
	for (const auto& [buildingName, building]: countryBuildings)
		if (nationalBudgets.getSectorName(buildingName) && buildingName != "building_university")
			negotiableBuildings.emplace(buildingName, building);

	// Make buildings from template buildings
	// Only valid building will be added to the vector
	for (const auto& subState: subStatesByBudget)
	{
		subState->gatherPossibleBuildings(negotiableBuildings,
			 buildingGroups,
			 buildingTerrainModifiers,
			 buildingMapper,
			 lawsMap,
			 techMap.getTechs(),
			 stateTraits,
			 econDefines.getStateTraitStrength());
	}

	// Eliminate states with no building options
	std::erase_if(subStatesByBudget, [this, lawsMap](const std::shared_ptr<SubState>& subState) {
		return !subState->hasValidBuildings(buildingGroups, lawsMap, techMap.getTechs(), stateTraits);
	});

	return subStatesByBudget;
}

bool V3::EconomyManager::negotiateBuilding(const std::shared_ptr<SubState>& subState,
	 const std::map<std::string, std::shared_ptr<Sector>>& sectors,
	 const std::map<std::string, Law>& lawsMap,
	 const std::vector<std::shared_ptr<SubState>>& subStates,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
	 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
	 const double defaultRatio,
	 MarketTracker& market) const
{
	// Whether or not the negotiation succeeds, a building MUST be built, unless the state has nothing left it may build. Returns whether one was.

	// Find the building the state wants most that is in the country budget
	subState->weightBuildings(buildingGroups,
		 buildingTerrainModifiers,
		 buildingMapper,
		 lawsMap,
		 techMap.getTechs(),
		 stateTraits,
		 econDefines.getStateTraitStrength());
	for (const auto& building: subState->getBuildings())
	{
		if (building->getWeight() < 0)
			continue; // invalid by now, no people or no room left.
		const int baseCost = building->getConstructionCost();
		const auto& sector = nationalBudgets.getSectorName(building->getName());
		if (!sector)
		{
			continue; // silently skip buildings we're deliberately ignoring.
		}
		if (!sectors.contains(sector.value()))
		{
			Log(LogLevel::Error) << "Unknown Industrial Sector : " << sector.value() << ".";
			continue;
		}
		if (baseCost > sectors.at(sector.value())->getCPBudget())
		{
			continue;
		}

		// So we're a valid building in a valid sector and there is budget for us. Great!
		buildBuilding(building, subState, sectors.at(sector.value()), lawsMap, subStates, estimatedPMs, estimatedOwnershipFracs, defaultRatio, market);
		return true;
	}

	// Negotiation failed: the state picks its favorite of the buildings the biggest sector pays for, or its favorite of all if it has none,
	// and the biggest sector pays. Never one the treasury pays for: a sliver of a state with no land to farm would otherwise sink a whole
	// budget into construction sectors (24 in one 1828 Kachin). Picking from the biggest sector first keeps the leftovers in their sectors,
	// instead of piling them all into everyone's favorite, logging camps.
	if (sectors.empty())
		return false;
	const auto& biggestSector = getSectorWithMostBudget(sectors);
	if (const auto& favorite = pickFavoriteBuilding(*subState, *biggestSector, sectors); favorite)
	{
		buildBuilding(favorite, subState, biggestSector, lawsMap, subStates, estimatedPMs, estimatedOwnershipFracs, defaultRatio, market);
		return true;
	}

	// Only buildings the treasury pays for left? Then nothing gets built here.
	return false;
}

std::shared_ptr<V3::Building> V3::EconomyManager::pickFavoriteBuilding(const SubState& subState,
	 const Sector& biggestSector,
	 const std::map<std::string, std::shared_ptr<Sector>>& sectors) const
{
	std::shared_ptr<Building> favorite;
	for (const auto& building: subState.getBuildings())
	{
		if (building->getWeight() < 0 || buildingGroups.isGovernmentFunded(building->getBuildingGroup()))
			continue;
		const auto& sectorName = nationalBudgets.getSectorName(building->getName());
		if (sectorName == biggestSector.getName())
		{
			favorite = building;
			break;
		}
		// Art academies and such are not what a country builds with money it had meant for something else.
		if (sectorName && sectors.contains(*sectorName) && sectors.at(*sectorName)->isOwnBudgetOnly())
			continue;
		if (!favorite)
			favorite = building;
	}
	return favorite;
}

std::shared_ptr<V3::Sector> V3::EconomyManager::getSectorWithMostBudget(const std::map<std::string, std::shared_ptr<Sector>>& sectors)
{
	auto maxIter = std::ranges::max_element(sectors, [](const auto& lhs, const auto& rhs) {
		return lhs.second->getCPBudget() < rhs.second->getCPBudget();
	});

	return maxIter->second;
}

void V3::EconomyManager::buildBuilding(const std::shared_ptr<Building>& building,
	 const std::shared_ptr<SubState>& subState,
	 const std::shared_ptr<Sector>& sector,
	 const std::map<std::string, Law>& lawsMap,
	 const std::vector<std::shared_ptr<SubState>>& subStates,
	 const std::map<std::string, std::tuple<int, double>>& estimatedPMs,
	 const std::map<std::string, std::map<std::string, double>>& estimatedOwnershipFracs,
	 const double defaultRatio,
	 MarketTracker& market) const
{
	// SUBSTATE MUST SPEND ITS CP OR WE GET INFINITE LOOPS
	// Spend sector CP if possible

	// Pick a packet size!
	const int p =
		 Packet(*building, sector->getCPBudget(), econDefines.getPacketFactor(), *subState, subStates, lawsMap, techMap.getTechs(), stateTraits, buildingGroups)
			  .getSize();

	int cost = building->getConstructionCost() * p;
	subState->spendCPBudget(cost);
	sector->spendCP(cost);
	building->setLevel(building->getLevel() + p);
	subState->addEmployment(p * building->getWorkersPerLevel());
	subState->getOwner()->spendTreasury(p * building->getUpkeepPerLevel());

	// If arable, decrease arable land. This does have a side effect of no arable building being able to use more than 50% of the arable land
	const auto& arables = subState->getHomeState()->getArableResources();
	if (const auto& isArable = std::ranges::find(arables, building->getName()); isArable != arables.end())
	{
		subState->setResource("bg_agriculture", subState->getResource("bg_agriculture") - p);
	}

	// Track Demand
	market.integrateBuilding(*building,
		 p,
		 defaultRatio,
		 estimatedPMs,
		 PMGroups,
		 PMs,
		 buildingGroups,
		 estimatedOwnershipFracs,
		 lawsMap,
		 techMap.getTechs(),
		 stateTraits,
		 popTypeLoader.getPopTypes(),
		 buildings,
		 subState);
}

void V3::EconomyManager::removeSubStateIfFinished(std::vector<std::shared_ptr<SubState>>& subStates,
	 const std::vector<std::shared_ptr<SubState>>::iterator& subState,
	 const std::map<std::string, Law>& lawsMap) const
{
	if (!subState->get()->hasValidBuildings(buildingGroups, lawsMap, techMap.getTechs(), stateTraits))
	{
		if (subStates.size() >= 2)
		{
			// Carry over budget to current highest budgeted state.
			subStates[0]->spendCPBudget(-subState->get()->getCPBudget());
		}
		subStates.erase(subState);
	}
}

void V3::EconomyManager::investCapital(const std::map<std::string, std::shared_ptr<Country>>& countries) const
{
	Log(LogLevel::Info) << "-> Pops buying ownership shares.";

	// Each building get's it's ownership information from the ownership loader.
	// Ownership levels are apportioned.
	// Non-0 levels are further apportioned based on local/foreign/capital ownership
	int investedLevels = 0;
	int investedBuildings = 0;

	for (const auto& country: centralizedCountries)
	{
		InvestmentLedger ledger;
		ledger.overlordTag = country->getOverlord();

		if (const auto& overlordIt = countries.find(ledger.overlordTag); overlordIt != countries.end())
		{
			ledger.overlordCapital = overlordIt->second->getProcessedData().capitalStateName;
		}

		for (const auto& subState: country->getSubStates())
		{
			for (const auto& building: subState->getBuildings())
			{
				if (building->getLevel() == 0)
				{
					continue;
				}
				if (const auto levels = investInBuilding(*country, *subState, *building, ledger); levels)
				{
					investedLevels += *levels;
					investedBuildings += 1;
				}
			}
		}
	}
	Log(LogLevel::Info) << "<> Pops invested in " << investedLevels << " shares of " << investedBuildings << " buildings world-wide.";
}

void V3::EconomyManager::dropUnbuiltBuildings() const
{
	for (const auto& country: centralizedCountries)
		for (const auto& subState: country->getSubStates())
			subState->dropUnbuiltBuildings();
}

std::optional<int> V3::EconomyManager::investInBuilding(const Country& country, const SubState& subState, Building& building, InvestmentLedger& ledger) const
{
	// First assemble the investor weights conditional on the country's state-space
	const auto& ownershipMap = ownershipLoader.getOwnershipsFromBuilding(building.getName());
	const auto& investorFractions = calcInvestorFractions(ownershipMap, country);
	if (investorFractions.empty())
	{
		Log(LogLevel::Warning) << building.getName() << " has no ownership rules, and the game ignores buildings nobody owns. Check ownership.txt.";
		return std::nullopt;
	}

	// Now apportion the buildings out among the different investor types
	const auto& investorApportionment = apportionInvestors(building.getLevel(), investorFractions, ledger.investorIOUs);

	// For each investor class with assigned buildings, split owners between local/foreign/capital as directed
	auto investedLevels = 0;
	for (const auto& [type, levels]: investorApportionment)
	{
		if (levels == 0)
		{
			continue;
		}
		investedLevels += investInLevels(country, subState, building, type, levels, ownershipMap.at(type), ledger);
	}
	return investedLevels;
}

int V3::EconomyManager::investInLevels(const Country& country,
	 const SubState& subState,
	 Building& building,
	 const std::string& type,
	 const int levels,
	 const OwnershipData& ownership,
	 InvestmentLedger& ledger)
{
	int capitalLevels = 0, empireLevels = 0;

	// Send some owners to the capital, unless the building already is in it.
	// Local and capital owners would then be the same investor, written out twice.
	if (ownership.financialCenterFrac > 0 && !country.getProcessedData().capitalStateName.empty() &&
		 subState.getHomeStateName() != country.getProcessedData().capitalStateName)
	{
		std::map<std::string, double> capitalWeights{{"local", 1 - ownership.financialCenterFrac}, {"capital", ownership.financialCenterFrac}};
		capitalLevels = apportionInvestors(levels, capitalWeights, ledger.capitalIOUs).at("capital");
	}

	// Send some owners to the empire
	if (ownership.colonialFrac > 0 && !ledger.overlordTag.empty() && !ledger.overlordCapital.empty())
	{
		std::map<std::string, double> imperialWeights{{"local", 1 - ownership.colonialFrac}, {"overlord", ownership.colonialFrac}};
		empireLevels = apportionInvestors(levels, imperialWeights, ledger.overlordIOUs).at("overlord");
	}

	auto investedLevels = 0;
	if (levels - capitalLevels - empireLevels > 0)
	{
		building.addInvestor(levels - capitalLevels - empireLevels, type, subState.getHomeStateName(), country.getTag());
		investedLevels += levels - capitalLevels - empireLevels;
	}
	if (capitalLevels > 0)
	{
		building.addInvestor(capitalLevels, type, country.getProcessedData().capitalStateName, country.getTag());
		investedLevels += capitalLevels;
	}
	if (empireLevels > 0)
	{
		building.addInvestor(empireLevels, type, ledger.overlordCapital, ledger.overlordTag);
		investedLevels += empireLevels;
	}
	return investedLevels;
}

std::map<std::string, int> V3::EconomyManager::apportionInvestors(const int levels,
	 const std::map<std::string, double>& investorWeights,
	 std::map<std::string, double>& investorIOUs)
{
	int apportionedLevels = 0;
	std::priority_queue<std::tuple<double, std::string>> hamiltonQueue;
	std::map<std::string, int> investorLevels;

	// First apply IOUs so that minority owners still get buildings now and then.
	for (const auto& [investor, IOU]: investorIOUs)
	{
		if (!investorWeights.contains(investor))
		{
			continue;
		}

		if (IOU > 1)
		{
			investorLevels[investor] += 1;
			apportionedLevels += 1;
			investorIOUs[investor] -= 1;
		}

		if (apportionedLevels == levels)
		{
			break;
		}
	}
	const int repaidLevels = apportionedLevels;

	for (const auto& [investor, weight]: investorWeights)
	{
		const double weightedLevels = weight * (levels - repaidLevels);
		double apportionment;
		const double IOU = std::modf(weightedLevels, &apportionment);
		apportionedLevels += static_cast<int>(apportionment);
		investorLevels[investor] += static_cast<int>(apportionment);
		hamiltonQueue.emplace(IOU, investor);
	}
	while (apportionedLevels < levels && !hamiltonQueue.empty())
	{
		const auto& [_, investor] = hamiltonQueue.top();
		investorLevels[investor] += 1;
		apportionedLevels += 1;
		hamiltonQueue.pop();
	}
	while (!hamiltonQueue.empty())
	{
		const auto& [IOU, investor] = hamiltonQueue.top();

		const auto& it = investorIOUs.find(investor);
		if (it == investorIOUs.end())
		{
			investorIOUs.emplace(investor, IOU);
		}
		else
		{
			it->second += IOU;
		}
		hamiltonQueue.pop();
	}
	return investorLevels;
}

std::map<std::string, std::map<std::string, double>> V3::EconomyManager::estimateInvestorBuildings(const Country& country) const
{
	std::map<std::string, std::map<std::string, double>> buildingInvestorEstimates;

	for (const auto& building: ownershipLoader.getBuildingSectorMap() | std::views::keys)
	{
		double totalWeight = 0;
		std::map<std::string, double> investorWeights;
		const auto& ownershipMap = ownershipLoader.getOwnershipsFromBuilding(building);

		for (const auto& [type, data]: ownershipMap)
		{
			if (data.recognized && country.getProcessedData().type != "recognized")
			{
				continue;
			}

			totalWeight += data.weight;
			if (const auto& findIter = type.find("building"); findIter != std::string::npos)
				investorWeights[type] = data.weight;
		}
		if (totalWeight <= 0)
			continue;
		for (const auto& type: investorWeights | std::views::keys)
		{
			investorWeights[type] /= totalWeight;
		}
		for (const auto& [type, weight]: investorWeights)
		{
			const auto& data = ownershipMap.at(type);
			buildingInvestorEstimates[building][type] = weight - weight * (data.colonialFrac + data.financialCenterFrac);
		}
	}
	return buildingInvestorEstimates;
}

std::map<std::string, double> V3::EconomyManager::calcInvestorFractions(const std::map<std::string, OwnershipData>& ownershipMap, const Country& country)
{
	std::map<std::string, double> investorWeights;

	double totalWeight = 0;
	for (const auto& [type, investorData]: ownershipMap)
	{
		if (investorData.recognized && country.getProcessedData().type != "recognized")
		{
			continue;
		}

		investorWeights[type] = investorData.weight;
		totalWeight += investorData.weight;
	}
	if (totalWeight <= 0)
	{
		investorWeights.clear();
		return investorWeights;
	}

	// Turn weights into fractions
	for (const auto& type: investorWeights | std::views::keys)
	{
		investorWeights[type] /= totalWeight;
	}

	return investorWeights;
}

void V3::EconomyManager::loadTerrainModifierMatrices(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading Terrain Modifier Matrices.";

	TerrainModifierLoader terrainModifierLoader;
	terrainModifierLoader.loadTerrainModifiers(filePath / "configurables/economy/terrain_econ_modifiers.txt");

	stateTerrainModifiers = terrainModifierLoader.getTerrainStateModifiers();
	buildingTerrainModifiers = terrainModifierLoader.getTerrainBuildingModifiers();

	Log(LogLevel::Info) << "<> Loaded " << stateTerrainModifiers.size() << " state and " << buildingTerrainModifiers.size() << " building terrain modifiers.";
}

void V3::EconomyManager::loadStateTraits(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading State Traits.";

	StateModifierLoader stateModifierLoader;
	stateModifierLoader.loadStateModifiers(modFS);
	stateTraits = stateModifierLoader.getStateModifiers();

	Log(LogLevel::Info) << "<> Loaded " << stateTraits.size() << " state traits.";
}

void V3::EconomyManager::loadBuildingInformation(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading building information.";

	BuildingLoader buildingLoader;
	BuildingGroupLoader buildingGroupLoader;
	ProductionMethodLoader PMLoader;
	ProductionMethodGroupLoader PMGroupLoader;

	buildingLoader.loadBuildings(modFS);
	buildingGroupLoader.loadBuildingGroups(modFS);
	PMLoader.loadPMs(modFS);
	PMGroupLoader.loadPMGroups(modFS);

	buildings = buildingLoader.getBuildings();
	buildingGroups = buildingGroupLoader.getBuildingGroups();
	PMs = PMLoader.getPMs();
	PMGroups = PMGroupLoader.getPMGroups();

	Log(LogLevel::Info) << "<> Loaded " << buildings.size() << " buildings, " << buildingGroups.getBuildingGroupMap().size() << " building groups, "
							  << PMs.size() << " PMs and " << PMGroups.size() << " PM groups.";
}

void V3::EconomyManager::loadBuildingMappings(const std::filesystem::path& filePath)
{
	buildingMapper.loadBuildingMappings(filePath / "configurables/economy/buildings_map.txt");
}

void V3::EconomyManager::loadPMMappings(const std::filesystem::path& filePath)
{
	PMMapper.loadRules(filePath / "configurables/economy/production_method_rules.txt");
}

void V3::EconomyManager::loadEconDefines(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading economy defines.";

	econDefines.loadEconDefines(filePath / "configurables/economy/econ_defines.txt");

	Log(LogLevel::Info) << "<> Economy defines loaded.";
}

void V3::EconomyManager::loadNationalBudgets(const std::filesystem::path& filePath)
{
	nationalBudgets.loadNationalBudget(filePath / "configurables/economy/national_budget.txt");
	nationalBudgets.buildBuildingSectorMap();
}

void V3::EconomyManager::loadOwnerships(const std::filesystem::path& filePath)
{
	ownershipLoader.loadOwnership(filePath / "configurables/economy/ownership.txt");
}

void V3::EconomyManager::loadTechMap(const commonItems::ModFilesystem& modFS)
{
	techMap.loadTechs(modFS);
}

void V3::EconomyManager::loadDemand(const commonItems::ModFilesystem& modFS)
{
	demand.loadGoods(modFS);
	demand.loadPopNeeds(modFS);
	demand.loadBuyPackages(modFS);
}

void V3::EconomyManager::loadPopTypes(const commonItems::ModFilesystem& modFS)
{
	popTypeLoader.loadPopTypes(modFS);
}
