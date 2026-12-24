#include "SubState.h"
#include "BuildingMapper/BuildingMapper.h"
#include "CountryManager/EU5Country.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "EconomyManager/Building/Building.h"
#include "EconomyManager/Building/BuildingGroup.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include "Province.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "SortMap.h"
#include "State.h"
#include "StateModifier.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <ranges>

bool V3::SubState::isValidDemographicToken(const std::string& token)
{
	// Cultures and religions are script identifiers. Empty strings, "none", and anything with spaces, quotes, braces or other
	// punctuation in it is the residue of a removed mod or a mangled save. We don't want any of it in Vic3 pops.
	if (token.empty() || token == "none")
		return false;

	return std::ranges::all_of(token, [](const char letter) {
		return std::isalnum(static_cast<unsigned char>(letter)) || letter == '_' || letter == '-' || letter == '.';
	});
}

std::optional<std::string> V3::SubState::getDominantToken(const std::map<std::string, double>& census)
{
	if (census.empty())
		return std::nullopt;

	const auto highest = std::ranges::max_element(census, [](const auto& p1, const auto& p2) {
		return p1.second < p2.second;
	});
	return highest->first;
}

V3::SubState::SubState(std::shared_ptr<State> theHomeState, ProvinceMap theProvinces): homeState(std::move(theHomeState)), provinces(std::move(theProvinces))
{
	calculateTerrainFrequency();
}

void V3::SubState::setProvinces(const ProvinceMap& theProvinces)
{
	provinces = theProvinces;
	calculateTerrainFrequency();
}

int V3::SubState::getResource(const std::string& theResource) const
{
	if (const auto resource = resources.find(theResource); resource != resources.end())
	{
		return resource->second;
	}
	return 0;
}

double V3::SubState::getTerrainFrequency(const std::string& theTerrain) const
{
	if (const auto terrain = terrainFrequency.find(theTerrain); terrain != terrainFrequency.end())
	{
		return terrain->second;
	}
	return 0;
}

double V3::SubState::getOverPopulation() const
{
	// TODO(Gawquon) Have this check type of subsistence, they give different amount of jobs now. Also capacity is land * jobs / working_adult_ratio.
	const double pops = subStatePops.getPopCount();
	const double capacity = getResource("bg_agriculture") * 5000.0; // One arable land supports roughly 5k people.
	if (capacity < 5000)
	{
		return 10.0;
	}
	const auto ratio = pops / capacity;
	if (ratio < 1.0)
	{
		return 1.0;
	}
	return ratio;
}

void V3::SubState::gatherPossibleBuildings(const std::map<std::string, Building>& templateBuildings,
	 const BuildingGroups& buildingGroups,
	 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
	 const mappers::BuildingMapper& buildingMapper,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap,
	 const double traitStrength)
{
	for (const auto& templateBuilding: templateBuildings | std::views::values)
	{
		if (!isBuildingValid(templateBuilding, buildingGroups, lawsMap, techMap, traitMap))
		{
			continue;
		}

		// New building from template. Initialize weight and add to substate
		const auto building = std::make_shared<Building>(templateBuilding);

		building->setWeight(calcBuildingWeight(*building, buildingGroups, buildingTerrainModifiers, buildingMapper, lawsMap, techMap, traitMap, traitStrength));
		buildings.push_back(building);
	}
	sortBuildingsByWeight();
}

void V3::SubState::weightBuildings(const BuildingGroups& buildingGroups,
	 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
	 const mappers::BuildingMapper& buildingMapper,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap,
	 const double traitStrength)
{
	for (const auto& building: buildings)
	{
		building->setWeight(calcBuildingWeight(*building, buildingGroups, buildingTerrainModifiers, buildingMapper, lawsMap, techMap, traitMap, traitStrength));
	}

	sortBuildingsByWeight();
}

void V3::SubState::sortBuildingsByWeight()
{
	std::ranges::sort(buildings, [](const std::shared_ptr<Building>& lhs, const std::shared_ptr<Building>& rhs) {
		return lhs->getWeight() > rhs->getWeight();
	});
}

bool V3::SubState::restoreImportedPops()
{
	if (importedPops.getPopCount() == 0)
		return false;
	subStatePops = importedPops;
	importedPops = SubStatePops();
	return true;
}

bool V3::SubState::isCoastal() const
{
	return std::ranges::any_of(provinces, [this](const auto& province) {
		return province.second->isCoastal();
	});
}

std::optional<std::string> V3::SubState::getOwnerTag() const
{
	if (owner)
		return owner->getTag();
	return std::nullopt;
}

const std::string& V3::SubState::getHomeStateName() const
{
	if (homeState)
	{
		return homeState->getName();
	}
	else
	{
		static const std::string empty;
		Log(LogLevel::Warning) << "Attempted to access the name of a nullptr state from a substate. Returning empty name.";
		return empty;
	}
}

bool V3::SubState::greaterBudget(const std::shared_ptr<SubState>& lhs, const std::shared_ptr<SubState>& rhs)
{
	return lhs->getCPBudget() > rhs->getCPBudget();
}

void V3::SubState::calculateTerrainFrequency()
{
	for (const auto& province: std::views::values(provinces))
	{
		if (province->isCoastal())
		{
			// Create in effect coastal_mountains, coastal_plains, etc. terrain.
			terrainFrequency["coastal"] += 0.5;
			terrainFrequency[province->getTerrain()] += 0.5;
		}
		else
		{
			terrainFrequency[province->getTerrain()] += 1;
		}
	}

	const auto& frequencies = std::views::values(terrainFrequency);
	const double total = std::reduce(frequencies.begin(), frequencies.end());

	for (const auto& [terrain, count]: terrainFrequency)
	{
		terrainFrequency[terrain] = count / total;
	}
}

double V3::SubState::getPopInfrastructure(const std::map<std::string, Tech>& techMap, const int popPerInfrastructure) const
{
	const double popInfra = subStatePops.getPopCount() * owner->getTechInfraMult(techMap) / popPerInfrastructure;
	if (const int cap = owner->getTechInfraCap(techMap); popInfra > cap)
	{
		return cap;
	}
	return popInfra;
}

std::pair<int, double> V3::SubState::getStateInfrastructureModifiers(const StateModifiers& theStateModifiers) const
{
	int bonus = 0;
	double mult = 0;
	for (const auto& stateModifier: getHomeState()->getTraits())
	{
		if (!theStateModifiers.contains(stateModifier))
		{
			// should never happen
			continue;
		}
		bonus += theStateModifiers.at(stateModifier)->getInfrastructureBonus();
		mult += theStateModifiers.at(stateModifier)->getInfrastructureMult();
	}
	return std::make_pair(bonus, mult);
}

double V3::SubState::calcBuildingTerrainWeight(const std::string& building,
	 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers) const
{
	double theWeight = 0.0;
	// Weight due to terrain
	for (const auto& [terrain, frequency]: terrainFrequency)
	{
		if (!buildingTerrainModifiers.contains(terrain))
			continue;
		if (!buildingTerrainModifiers.at(terrain).contains(building))
			continue;

		theWeight += frequency * buildingTerrainModifiers.at(terrain).at(building);
	}
	return theWeight;
}

double V3::SubState::calcBuildingEU5Weight(const Building& building, const mappers::BuildingMapper& buildingMapper, const BuildingGroups& buildingGroups) const
{
	// Weight from EU5 buildings and raw materials that map to this VIC3 building, in the substate's weighted data.
	// A substate made from 5 full chunks each holding a brewery weighs 0.5 for building_food_industry. EU5 buildings have levels, so a
	// level 3 brewery counts thrice, and a location producing wheat counts as one.
	// Towns, cities and megalopolises lean towards urban buildings, as that's where EU5 kept its workshops.
	const auto& category = buildingGroups.getAncestralCategory(building.getBuildingGroup());
	const bool urban = category && *category == "urban";

	double totalWeight = 0;
	for (const auto& [weightedData, dataWeight]: weightedSourceProvinceData)
	{
		for (const auto& [eu5Building, levels]: weightedData.buildingLevels)
			if (buildingMapper.getVic3Buildings(eu5Building).contains(building.getName()))
				totalWeight += dataWeight * std::max(levels, 1) / 10;
		if (buildingMapper.getVic3BuildingsForRawMaterial(weightedData.rawMaterial).contains(building.getName()))
			totalWeight += dataWeight / 10;
		if (urban && (weightedData.rank == "town" || weightedData.rank == "city" || weightedData.rank == "megalopolis"))
			totalWeight += dataWeight / (weightedData.rank == "town" ? 20.0 : 10.0);
	}

	// Diminishing returns past 5 buildings
	if (totalWeight <= 0.5)
		return totalWeight;

	// The lower this coefficient the more powerful the diminishing effect
	constexpr double diminishingCoefficient = 0.8;
	return 0.5 + diminishingCoefficient * (totalWeight - 0.5) / log10(1 + totalWeight);
}

double V3::SubState::calcBuildingTraitWeight(const Building& building, const std::map<std::string, StateModifier>& traitMap, const double traitStrength) const
{
	// Weight from having state traits that boost the building or building_group of building
	// Goods outputs will be done later in PM pass

	const auto& buildingGroupName = building.getBuildingGroup();
	const auto& subStateTraits = getHomeState()->getTraits();
	for (const auto& trait: subStateTraits)
	{
		if (!traitMap.contains(trait))
			continue;
		const auto& modifier = traitMap.at(trait);

		// take building if present, otherwise take building group. Don't stack both.
		if (modifier.getBuildingModifiersMap().contains(building.getName()))
			return 1 + modifier.getBuildingModifiersMap().at(building.getName()) * traitStrength;
		if (modifier.getBuildingGroupModifiersMap().contains(buildingGroupName))
			return 1 + modifier.getBuildingGroupModifiersMap().at(buildingGroupName) * traitStrength;
	}
	return 1;
}

double V3::SubState::calcBuildingInvestmentWeight(const Building& building) const
{
	// Weight modifier due to amount already built of given Building
	// Simple percentage
	if (originalCPBudget <= 0)
	{
		return 1;
	}

	return std::max(1 - building.getConstructionCost() * building.getLevel() / static_cast<double>(originalCPBudget), 0.0);
}

double V3::SubState::calcBuildingIndustrialWeight(const Building& building, const BuildingGroups& buildingGroups) const
{
	// Must be at least a little bit industrial for this.
	// If you're industrial then check for incorporation.
	if (owner->getIndustryFactor() > 0 && owner->getProcessedData().civLevel >= 40)
		return calcBuildingIncorporationWeight(building, buildingGroups);

	// You're non-industrial so urban buildings are not built.
	const auto& category = buildingGroups.getAncestralCategory(building.getBuildingGroup());
	if (category)
	{
		if (*category == "urban")
			return 0;
	}

	// If building isn't urban, run incorporation check.
	return calcBuildingIncorporationWeight(building, buildingGroups);
}

double V3::SubState::calcBuildingOverPopulationWeight(const Building& building, const BuildingGroups& buildingGroups) const
{
	auto overPop = getOverPopulation();
	if (overPop <= 1.0)
	{
		return 1.0;
	}
	if (buildingGroups.usesArableLand(building.getBuildingGroup()))
	{
		return 1.0;
	}
	return overPop;
}

double V3::SubState::calcBuildingIncorporationWeight(const Building& building, const BuildingGroups& buildingGroups) const
{
	// Only adjust unincorporated states.
	if (isIncorporated())
		return 1;

	// Unknown building group? That's a modded building we can't reason about. Let it be.
	if (!buildingGroups.getBuildingGroupMap().contains(building.getBuildingGroup()))
		return 1;

	// Build fewer urban and military buildings for unincorps.
	auto buildingGroup = buildingGroups.getBuildingGroupMap().at(building.getBuildingGroup());
	if (buildingGroup->getCategory())
	{
		if (*buildingGroup->getCategory() == "urban")
			return 0.8;
	}
	if (buildingGroup->getName() == "bg_military")
		return 0.4;

	auto generation = 0;
	while (buildingGroup->getParentName() && generation++ < 50) // 50 generations means a parent_group loop.
	{
		if (!buildingGroups.getBuildingGroupMap().contains(*buildingGroup->getParentName()))
			break; // Broken hierarchy. Stop climbing.
		buildingGroup = buildingGroups.getBuildingGroupMap().at(*buildingGroup->getParentName());
		if (buildingGroup->getCategory())
		{
			if (*buildingGroup->getCategory() == "urban")
				return 0.8;
		}
		if (buildingGroup->getName() == "bg_military")
			return 0.4;
	}

	// If building isn't urban or military, no effect.
	return 1;
}

bool V3::SubState::isBuildingValid(const Building& building,
	 const BuildingGroups& buildingGroups,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap) const
{
	if (!canSupportBuilding(building))
	{
		return false;
	}
	if (!canConstructBuilding(building))
	{
		return false;
	}
	// Unincorporated states shouldn't build any heavy industry.
	if (!isIncorporated() && building.getBuildingGroup() == "bg_heavy_industry")
	{
		return false;
	}
	if (!hasRGO(building, buildingGroups))
	{
		return false;
	}
	if (!hasCapacity(building, buildingGroups, lawsMap, techMap, traitMap))
	{
		return false;
	}
	return true;
}

bool V3::SubState::canSupportBuilding(const Building& building) const
{
	// Government Admin is a special case, we're not building it.
	if (building.getName() == "building_government_administration" || building.getName() == "building_port")
	{
		return false;
	}
	// Nobody to work it, nobody to build it. Starting economies that can't staff their factories don't stay economies for long.
	if (building.getWorkersPerLevel() > getAvailableWorkforce())
	{
		return false;
	}
	// Nor can we build what the treasury can't pay for every week. Factories pay their own way, barracks and universities don't.
	if (building.getUpkeepPerLevel() > 0 && building.getUpkeepPerLevel() > owner->getTreasuryHeadroom())
	{
		return false;
	}
	if (building.isCoastalOnly() && !isCoastal())
	{
		return false;
	}
	return true;
}

bool V3::SubState::canConstructBuilding(const Building& building) const
{
	if (!building.isBuildable())
	{
		return false;
	}
	// Economy builder will ignore all monuments, canals, and power block statues.
	if (building.isUnique() || building.isStatue() || building.isMonumental())
	{
		return false;
	}
	// We can only build what we have the tech for.
	if (!getOwner()->hasAnyOfTech(building.getUnlockingTechs()))
	{
		return false;
	}
	// Important, can't build a building if we have no CP to build it. This is what ends the loop.
	if (building.getConstructionCost() > CPBudget)
	{
		return false;
	}
	return true;
}

bool V3::SubState::hasValidBuildings(const BuildingGroups& buildingGroups,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap) const
{
	return std::ranges::any_of(buildings, [this, buildingGroups, lawsMap, techMap, traitMap](const std::shared_ptr<Building>& building) {
		return isBuildingValid(*building, buildingGroups, lawsMap, techMap, traitMap);
	});
}

int V3::SubState::getBuildingCapacity(const Building& building,
	 const BuildingGroups& buildingGroups,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap) const
{
	// Whatever else caps us, we can't grow past the people available to work here.
	int workforceCapacity = INT_MAX;
	if (building.getWorkersPerLevel() > 0)
		workforceCapacity = building.getLevel() + static_cast<int>(getAvailableWorkforce() / building.getWorkersPerLevel());
	if (building.getUpkeepPerLevel() > 0)
		workforceCapacity =
			 std::min(workforceCapacity, building.getLevel() + static_cast<int>(std::max(0.0, owner->getTreasuryHeadroom()) / building.getUpkeepPerLevel()));

	if (building.isCappedByGov())
	{
		return std::min(getGovCapacity(building.getName(), lawsMap, techMap, traitMap), workforceCapacity);
	}

	if (const auto& isCapped = buildingGroups.tryGetIsCapped(building.getBuildingGroup()); isCapped && isCapped.value())
	{
		return std::min(getRGOCapacity(building), workforceCapacity);
	}

	return workforceCapacity;
}

double V3::SubState::getTotalDev() const
{
	// EU5 development of our source locations. Garbage (NaN, negatives) counts for nothing.
	return std::accumulate(weightedSourceProvinceData.begin(), weightedSourceProvinceData.end(), 0.0, [](double sum, const auto& sourceProv) {
		if (!std::isfinite(sourceProv.first.development) || sourceProv.first.development <= 0)
			return sum;
		return sum + sourceProv.first.development;
	});
}

bool V3::SubState::hasCapacity(const Building& building,
	 const BuildingGroups& buildingGroups,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap) const
{
	// Check building cap first. The cap is the most levels a state may hold, not how many more we may add.
	if (building.isCappedByGov())
	{
		return getGovCapacity(building.getName(), lawsMap, techMap, traitMap) > building.getLevel();
	}

	// If no cap on building, return true.
	if (const auto& isCapped = buildingGroups.tryGetIsCapped(building.getBuildingGroup()); (isCapped && !isCapped.value()) || !isCapped)
	{
		return true;
	}
	// Then check building group cap. Arable land shrinks as we build on it, while other resources (logging camps, mines) stay what
	// the state has, so those must still have room above what's built.
	const auto& arables = homeState->getArableResources();
	if (std::ranges::find(arables, building.getName()) != arables.end())
		return getRGOCapacity(building) > 0;
	return getRGOCapacity(building) > building.getLevel();
}

int V3::SubState::getRGOCapacity(const Building& building) const
{
	/*
	 NOTE: prior to 1.12 we had to deal with a hierarchy of building groups. Nowadays the buildings are listed directly if allowed in a state.
	 Resources are stored in SubState, already calculated from State and landshare. Also, we already manually assigned arable_land as "bg_agriculture" capped
	 resource in all substates.

	 arable_land = 120
	 arable_resources = { "building_wheat_farm" "building_livestock_ranch" "building_cotton_plantation" }
	 capped_resources = {
		building_coal_mine = 10
		building_lead_mine = 27
		building_iron_mine = 10
		building_fishing_wharf = 7
	 }
	 */

	const std::set<std::string> stateArables = {homeState->getArableResources().begin(), homeState->getArableResources().end()};

	// Is this a mineral-type, or agroculturally capped resource?
	if (resources.contains(building.getName()))
	{
		return resources.at(building.getName());
	}

	// Maybe an arable one?
	if (stateArables.contains(building.getName()))
	{
		if (resources.contains("bg_agriculture"))
			return resources.at("bg_agriculture");
		else
			return 0;
	}

	return 0;
}

int V3::SubState::getGovCapacity(const std::string& building,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap) const
{
	const auto nationwide = owner->getGovBuildingMax(building, lawsMap, techMap);
	const auto traits =
		 std::accumulate(homeState->getTraits().begin(), homeState->getTraits().end(), 0, [building, traitMap](const int sum, const std::string& trait) {
			 if (!traitMap.contains(trait))
			 {
				 Log(LogLevel::Error) << "Couldn't find state trait definition for: " << trait;
				 return sum;
			 }
			 if (const auto bonus = traitMap.at(trait).getMaxBuildingBonus(building); bonus)
			 {
				 return sum + bonus.value();
			 }

			 return sum;
		 });
	return nationwide + traits;
}

bool V3::SubState::hasRGO(const Building& building, const BuildingGroups& buildingGroups) const
{
	if (!buildingGroups.getBuildingGroupMap().contains(building.getBuildingGroup()))
		return false;

	if (const auto& isCapped = buildingGroups.tryGetIsCapped(building.getBuildingGroup()); (isCapped && !isCapped.value()) || !isCapped)
		return true;

	if (const auto& arables = homeState->getArableResources(); std::ranges::find(arables, building.getName()) != arables.end())
		return true;

	return homeState->getCappedResources().contains(building.getName());
}

double V3::SubState::calcBuildingWeight(const Building& building,
	 const BuildingGroups& buildingGroups,
	 const std::map<std::string, std::map<std::string, double>>& buildingTerrainModifiers,
	 const mappers::BuildingMapper& buildingMapper,
	 const std::map<std::string, Law>& lawsMap,
	 const std::map<std::string, Tech>& techMap,
	 const std::map<std::string, StateModifier>& traitMap,
	 const double traitStrength) const
{
	if (!isBuildingValid(building, buildingGroups, lawsMap, techMap, traitMap))
	{
		return -1;
	}

	const double terrainWeight = calcBuildingTerrainWeight(building.getName(), buildingTerrainModifiers);
	const double sourceBuildingWeight = calcBuildingEU5Weight(building, buildingMapper, buildingGroups);
	const double traitWeight = calcBuildingTraitWeight(building, traitMap, traitStrength);
	const double investmentWeight = calcBuildingInvestmentWeight(building);
	const double industrialWeight = calcBuildingIndustrialWeight(building, buildingGroups);
	const double overPopWeight = calcBuildingOverPopulationWeight(building, buildingGroups);

	return (1 + terrainWeight + sourceBuildingWeight) * traitWeight * investmentWeight * industrialWeight * overPopWeight;
}

void V3::SubState::calculateInfrastructure(const StateModifiers& theStateModifiers, const std::map<std::string, Tech>& techMap, const int popPerInfrastructure)
{
	const double popInfra = getPopInfrastructure(techMap, popPerInfrastructure);
	auto [stateModBonus, stateModMultipliers] = getStateInfrastructureModifiers(theStateModifiers);

	// Principal = Base + isCoastal(substate lvl) + State modifier bonus + (Pop * tech)_capped.
	const double infraBase = 3 + 2 * isCoastal() + stateModBonus + popInfra;

	// Multipliers are additive, market capital + incorporation status + state modifier multipliers.
	double multipliers = 0.25 * marketCapital + -0.25 * !isIncorporated() + stateModMultipliers;
	multipliers = std::max(0.0, multipliers + 1);

	infrastructure = infraBase * multipliers;
}

std::pair<std::string, std::string> V3::SubState::getOwnerDemographics() const
{
	// What does our owner look like back in EU5? This is our second line of defense for broken pops.
	if (!owner || !owner->getSourceCountry())
		return {};

	std::pair<std::string, std::string> toReturn;
	if (isValidDemographicToken(owner->getSourceCountry()->getPrimaryCulture()))
		toReturn.first = owner->getSourceCountry()->getPrimaryCulture();
	if (isValidDemographicToken(owner->getSourceCountry()->getReligion()))
		toReturn.second = owner->getSourceCountry()->getReligion();
	return toReturn;
}

std::pair<std::optional<std::string>, std::optional<std::string>> V3::SubState::getLocationDemographics(const SourceProvinceData& sourceData)
{
	std::map<std::string, double> cultureCensus;
	std::map<std::string, double> religionCensus;
	for (const auto& pop: sourceData.pops)
	{
		if (!std::isfinite(pop.getSize()) || pop.getSize() <= 0)
			continue;
		if (isValidDemographicToken(pop.getCulture()))
			cultureCensus[pop.getCulture()] += pop.getSize();
		if (isValidDemographicToken(pop.getReligion()))
			religionCensus[pop.getReligion()] += pop.getSize();
	}
	return {getDominantToken(cultureCensus), getDominantToken(religionCensus)};
}

std::vector<EU5::Pop> V3::SubState::sterilizeSourcePops(const SourceProvinceData& sourceData,
	 const std::string& defaultCulture,
	 const std::string& defaultReligion,
	 DemographicFixes& fixes) const
{
	// Every pop that comes in is suspect. Sizes must be sane, cultures and religions must look like something a game could use.
	// When they don't, we go fishing for a replacement: first among the location's other pops, then the owner, then the default
	// we were given (usually whatever vanilla has in this state).

	const auto [locationCulture, locationReligion] = getLocationDemographics(sourceData);
	const auto& [ownerCulture, ownerReligion] = getOwnerDemographics();

	std::vector<EU5::Pop> sterilizedPops;
	for (const auto& pop: sourceData.pops)
	{
		if (!std::isfinite(pop.getSize()) || pop.getSize() < 0)
		{
			Log(LogLevel::Debug) << "Location " << sourceData.name << " has a " << pop.getCulture() << "/" << pop.getReligion() << " pop of size " << pop.getSize()
										<< ". Dropping it.";
			++fixes.brokenSizes;
			continue;
		}
		if (pop.getSize() == 0)
			continue; // Nothing to see here.

		auto newPop = pop;
		if (!isValidDemographicToken(pop.getCulture()))
		{
			std::string replacement;
			if (locationCulture)
				replacement = *locationCulture;
			else if (!ownerCulture.empty())
				replacement = ownerCulture;
			else
				replacement = defaultCulture;
			Log(LogLevel::Debug) << "Location " << sourceData.name << " has a pop with invalid culture \"" << pop.getCulture() << "\", substituting "
										<< replacement << ".";
			++fixes.invalidCultures;
			newPop.setCulture(replacement);
		}
		if (!isValidDemographicToken(pop.getReligion()))
		{
			std::string replacement;
			if (locationReligion)
				replacement = *locationReligion;
			else if (!ownerReligion.empty())
				replacement = ownerReligion;
			else
				replacement = defaultReligion;
			Log(LogLevel::Debug) << "Location " << sourceData.name << " has a pop with invalid religion \"" << pop.getReligion() << "\", substituting "
										<< replacement << ".";
			++fixes.invalidReligions;
			newPop.setReligion(replacement);
		}
		sterilizedPops.emplace_back(newPop);
	}
	return sterilizedPops;
}

EU5::Pop V3::SubState::mapSourcePop(const EU5::Pop& pop,
	 const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& defaultCulture,
	 const std::string& defaultReligion,
	 DemographicFixes& fixes) const
{
	// The pop is sterilized, so its culture and religion at least look like something. They are EU5 names though - unless
	// sterilization had to go all the way to the defaults, which are Vic3 names already and need no mapping.
	auto mappedPop = pop;
	const auto& stateName = getHomeStateName();
	const auto ownerTag = getOwnerTag().value_or("");

	// Religion first, rules can want it for culture.
	if (pop.getReligion() != defaultReligion || religionLoader.containsReligion(pop.getReligion()))
	{
		if (const auto& religionMatch = religionMapper.getV3Religion(pop.getReligion()); religionMatch)
		{
			mappedPop.setReligion(*religionMatch);
		}
		else
		{
			Log(LogLevel::Debug) << "Substate in " << stateName << " has a pop with unknown EU5 religion " << pop.getReligion() << ", substituting "
										<< defaultReligion << ".";
			++fixes.unknownReligions;
			mappedPop.setReligion(defaultReligion);
		}
	}

	if (pop.getCulture() != defaultCulture || cultureLoader.containsCulture(pop.getCulture()))
	{
		if (!cultureLoader.containsCulture(pop.getCulture()))
		{
			// A culture EU5 doesn't know (a removed mod, a broken save). Passing it through would leave Vic3 with a culture nobody defined.
			Log(LogLevel::Debug) << "Substate in " << stateName << " has a pop with unknown EU5 culture " << pop.getCulture() << ", substituting "
										<< defaultCulture << ".";
			++fixes.unknownCultures;
			mappedPop.setCulture(defaultCulture);
		}
		else
		{
			const auto neoCultureRequest = cultureMapper.isNeoCultureCandidate(clayManager, cultureLoader, pop.getCulture(), stateName);
			if (const auto& cultureMatch = cultureMapper
					  .cultureMatch(clayManager, cultureLoader, religionLoader, pop.getCulture(), pop.getReligion(), stateName, ownerTag, neoCultureRequest);
				 cultureMatch && !cultureMatch->empty())
			{
				mappedPop.setCulture(*cultureMatch);
			}
			else
			{
				// This should happen literally never unless there is a system error in one of the mapping rules.
				Log(LogLevel::Debug) << "No culture match for: " << pop.getCulture() << "/" << pop.getReligion() << " in " << stateName << " for " << ownerTag
											<< ", substituting " << defaultCulture << ".";
				++fixes.unmatchedCultures;
				mappedPop.setCulture(defaultCulture);
			}
		}
	}

	return mappedPop;
}

void V3::SubState::convertDemographics(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& defaultCulture,
	 const std::string& defaultReligion)
{
	// Just a sanity check which should never fail. Owner we may not have yet: unowned EU5 land shoved into substates waits for a
	// generated country, and that country is generated from these very demographics.
	if (!homeState)
	{
		Log(LogLevel::Error) << "Not converting demographics in insane substate!";
		return;
	}

	// Every source location already carries the share of its people that falls into this substate (we cut them down when splitting
	// chunks), so all we need to do is clean them up, map them and sum them. Demographics are those same people, merged by culture and
	// religion, for Vanilla population mode where we only borrow their colors.

	demographicFixes = {};
	std::vector<EU5::Pop> newSourcePops;
	std::map<std::pair<std::string, std::string>, double> demoSizes; // culture/religion -> size

	// A substate easily holds hundreds of pops but only a handful of culture/religion pairs. State and owner are the same for all
	// of them, so is the mapping, and we don't need to ask (and warn) more than once.
	std::map<std::pair<std::string, std::string>, std::pair<std::string, std::string>> theCache; // eu5 culture/religion -> vic3 culture/religion

	for (const auto& sourceData: weightedSourceProvinceData | std::views::keys)
	{
		for (const auto& pop: sterilizeSourcePops(sourceData, defaultCulture, defaultReligion, demographicFixes))
		{
			const auto eu5Pair = std::pair(pop.getCulture(), pop.getReligion());
			if (!theCache.contains(eu5Pair))
			{
				const auto& match =
					 mapSourcePop(pop, clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader, defaultCulture, defaultReligion, demographicFixes);
				theCache.emplace(eu5Pair, std::pair(match.getCulture(), match.getReligion()));
			}
			auto mappedPop = pop;
			mappedPop.setCulture(theCache.at(eu5Pair).first);
			mappedPop.setReligion(theCache.at(eu5Pair).second);
			cultureMapper.countNeoCulturePeople(pop.getCulture(), mappedPop.getCulture(), pop.getSize());
			newSourcePops.emplace_back(mappedPop);
			demoSizes[std::pair(mappedPop.getCulture(), mappedPop.getReligion())] += mappedPop.getSize();
		}
	}

	std::vector<Demographic> newDemographics;
	for (const auto& [demo, size]: demoSizes)
	{
		Demographic newDemo;
		newDemo.culture = demo.first;
		newDemo.religion = demo.second;
		// EU5 has no strata ratios we'd care about. Absolute sizes go into all three, generatePops() averages and normalizes them anyway.
		newDemo.upperRatio = size;
		newDemo.middleRatio = size;
		newDemo.lowerRatio = size;
		newDemographics.push_back(newDemo);
	}

	sourcePops.swap(newSourcePops);
	demographics.swap(newDemographics);
}

void V3::SubState::generatePops(int totalAmount, const int slaveAmount)
{
	// At this moment we're not concerned with pop types. HOWEVER, demographics do carry a varying amount of ratios,
	// which are (were?) supposed to apply to those types.
	//
	// For now, we'll sum those ratios together and divide by 3, averaging them out.

	if (demographics.empty())
		return;

	if (totalAmount <= 0)
		return;

	// *Technically* demoTotal should always equal 1.
	const auto demoTotal = std::accumulate(demographics.begin(), demographics.end(), 0.0, [](double sum, const auto& demo) {
		return sum + (demo.upperRatio + demo.middleRatio + demo.lowerRatio) / 3;
	});
	// Demographics summing to nothing have nothing to share the people out by.
	if (demoTotal <= 0)
		return;

	// TODO: plug in poptypes via PopPoints.h. If needed.
	for (const auto& demo: demographics)
	{
		const double demoSum = (demo.upperRatio + demo.middleRatio + demo.lowerRatio) / 3;
		if (totalAmount - slaveAmount >= 0)
		{
			auto pop = Pop(demo.culture, demo.religion, "", static_cast<int>(round(static_cast<double>(totalAmount - slaveAmount) * demoSum / demoTotal)));
			subStatePops.addPop(pop);
			if (slaveAmount > 0)
			{
				auto slavePop = Pop(demo.culture, demo.religion, "slaves", static_cast<int>(round(static_cast<double>(slaveAmount) * demoSum / demoTotal)));
				subStatePops.addPop(slavePop);
			}
		}
		else
		{
			Log(LogLevel::Warning) << "Substate in " << getHomeStateName() << " wants " << slaveAmount << " slaves but only gets " << totalAmount
										  << " pops! Bailing!";
		}
	}
}

int V3::SubState::generatePopsFromSource(const double populationMultiplier)
{
	// The people are already here, we just need to bring them over. Pops of the same culture, religion and type are merged into one,
	// so a state that sums twenty locations of french catholic peasants ends up with one fat french catholic pop instead of twenty slim ones.
	// Pop type stays blank as the game assigns jobs itself - except for slaves, which are a legal status, not a job.

	std::map<std::tuple<std::string, std::string, std::string>, double> popSizes; // culture/religion/type -> size
	auto dropped = 0;
	for (const auto& pop: sourcePops)
	{
		std::string type;
		if (pop.getType() == "slaves")
			type = "slaves";
		popSizes[std::tuple(pop.getCulture(), pop.getReligion(), type)] += pop.getSize();
	}

	for (const auto& [popKey, size]: popSizes)
	{
		const auto& [culture, religion, type] = popKey;
		const auto newSize = std::round(size * EU5PopSizeUnit * populationMultiplier);
		if (newSize <= 0)
			continue; // A few dozen people don't make a pop.
		if (!std::isfinite(newSize) || newSize > INT_MAX)
		{
			// Every pop got through sterilization on its own, but together they add up to more people than ever lived. Garbage.
			Log(LogLevel::Debug) << "Substate in " << getHomeStateName() << " has a " << culture << "/" << religion << " pop of " << newSize
										<< " people. Dropping it.";
			++dropped;
			continue;
		}
		subStatePops.addPop(Pop(culture, religion, type, static_cast<int>(newSize)));
	}
	return dropped;
}

double V3::SubState::getJob(const std::string& job) const
{
	return estimatedJobs.contains(job) ? estimatedJobs.at(job) : 0;
}

std::optional<std::string> V3::SubState::getPrimaryCulture() const
{
	if (subStatePops.getPopCount() == 0)
		return std::nullopt;

	std::map<std::string, int> census;
	for (const auto& pop: subStatePops.getPops())
	{
		if (pop.getCulture().empty())
			continue;
		census[pop.getCulture()] += pop.getSize();
	}
	if (census.empty())
	{
		Log(LogLevel::Error) << "State " << getHomeStateName() << " contains substate with blank culture pops!";
		return std::nullopt;
	}
	auto sorted = helpers::sortMap(census);
	return *sorted.begin();
}

std::set<std::string> V3::SubState::getProvinceIDs() const
{
	std::set<std::string> IDs;
	for (const auto& province: provinces | std::views::keys)
		IDs.emplace(province);
	return IDs;
}

void V3::SubState::dropUnbuiltBuildings()
{
	std::erase_if(buildings, [](const auto& building) {
		return building->getLevel() <= 0;
	});
}

void V3::SubState::setSubStateTypes(const std::set<std::string>& theTypes)
{
	subStateTypes = theTypes;
	subStateTypes.erase("treaty_port"); // Not a state type since 1.15: a treaty makes those.
}

void V3::SubState::setIncorporated(bool status)
{
	treatyPort = false;
	subStateTypes.clear();
	if (status)
		subStateTypes.emplace("incorporated");
	else
		subStateTypes.emplace("unincorporated");
}

void V3::SubState::setTreatyPort()
{
	subStateTypes.clear();
	subStateTypes.emplace("unincorporated");
	treatyPort = true;
}

void V3::SubState::vacateTreatyPortPops()
{
	// Goal of this function is to shift 80% of pops from this substate, which is a treaty port, to other substates in this homestate.
	// Otherwise the pops will starve.

	const auto totalPops = getSubStatePops().getPopCount();
	const auto popsToVacate = static_cast<int>(std::round(totalPops * 0.8));

	subStatePops.multiplyPops(0.2);
	homeState->distributeNonTreatyPortPops(popsToVacate);
}
