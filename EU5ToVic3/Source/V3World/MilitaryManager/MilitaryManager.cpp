#include "MilitaryManager.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "UnitTypeMapper/UnitTypeMapper.h"
#include "World.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <ranges>
#include <sstream>

namespace
{
bool isIdentifierChar(const char c)
{
	return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == ':';
}

// Sums "key = { ... count = N ... }" blocks in script text, a block without a count being one. History files are full of ?= and
// scopes our parser has no business with, so we read them as text.
int sumBlocks(const std::string& text, const std::string& key)
{
	auto total = 0;
	size_t position = 0;
	while ((position = text.find(key, position)) != std::string::npos)
	{
		const auto start = position;
		position += key.size();
		if (start > 0 && isIdentifierChar(text[start - 1]))
			continue;
		if (position < text.size() && isIdentifierChar(text[position]))
			continue;
		const auto brace = text.find_first_not_of(" \t\r\n=", position);
		if (brace == std::string::npos || text[brace] != '{' || text.find('=', position) > brace)
			continue;
		const auto end = text.find('}', brace);
		if (end == std::string::npos)
			break;
		const auto block = text.substr(brace + 1, end - brace - 1);
		auto count = 1;
		if (const auto countPos = block.find("count"); countPos != std::string::npos)
			if (const auto valuePos = block.find_first_not_of(" \t\r\n=", countPos + 5); valuePos != std::string::npos)
			{
				std::stringstream countStream(block.substr(valuePos));
				countStream >> count;
			}
		total += count;
		position = end;
	}
	return total;
}

std::string stripComments(const std::string& text)
{
	std::string stripped;
	stripped.reserve(text.size());
	auto inComment = false;
	for (const auto c: text)
	{
		if (c == '#')
			inComment = true;
		else if (c == '\n')
			inComment = false;
		if (!inComment)
			stripped += c;
	}
	return stripped;
}

// Scales amounts by ratio and rounds them so they still add up to the rounded scaled total. Largest remainders get the leftovers.
template <typename Key, typename Amount> std::map<Key, int> scale(const std::map<Key, Amount>& amounts, const double ratio)
{
	auto total = 0.0;
	for (const auto amount: amounts | std::views::values)
		total += amount;
	auto target = static_cast<int>(std::lround(total * ratio));

	std::map<Key, int> scaled;
	std::vector<std::pair<double, Key>> remainders;
	for (const auto& [key, amount]: amounts)
	{
		const auto exact = amount * ratio;
		const auto whole = static_cast<int>(std::floor(exact));
		if (whole > 0)
			scaled[key] = whole;
		target -= whole;
		remainders.emplace_back(exact - whole, key);
	}
	std::ranges::stable_sort(remainders, [](const auto& a, const auto& b) {
		return a.first > b.first;
	});
	for (const auto& key: remainders | std::views::values)
	{
		if (target <= 0)
			break;
		++scaled[key];
		--target;
	}
	return scaled;
}

// Where a home location is, in Vic3 terms. Many regiments share a home, so we remember.
std::string findHomeState(std::map<int, std::string>& homeStates,
	 const std::optional<int>& homeID,
	 const EU5::World& sourceWorld,
	 const mappers::ProvinceMapper& provinceMapper,
	 const V3::ClayManager& clayManager)
{
	if (!homeID)
		return {};
	if (const auto& itr = homeStates.find(*homeID); itr != homeStates.end())
		return itr->second;
	std::string stateName;
	if (const auto& location = sourceWorld.getProvinceManager().getSeenLocationByID(*homeID); location)
		for (const auto& v3Province: provinceMapper.getV3Provinces(location->getName()))
			if (const auto& state = clayManager.getProvinceStateName(v3Province); state)
			{
				stateName = *state;
				break;
			}
	homeStates.emplace(*homeID, stateName);
	return stateName;
}

struct ForceCounters
{
	int battalions = 0;
	int ships = 0;
	int moved = 0;
	int conscripted = 0;
	int dropped = 0;
	int landlocked = 0;
};

// One country's states and the battalions placed in them while its forces are raised.
// A battalion needs a level of barracks (conscripts one of a conscription center) in its state, and the army law caps those levels
// in every state. Vic3 disbands whatever doesn't fit, so we fit it ourselves: first into our other states, nearest first, then
// into the conscript pool.
class Garrison
{
  public:
	Garrison(const V3::Country& country, const V3::ClayManager& clayManager, const std::optional<int>& barrackCap, const std::optional<int>& conscriptCap):
		 clayManager(clayManager),
		 capital(country.getProcessedData().capitalStateName),
		 barrackCap(barrackCap),
		 conscriptCap(conscriptCap)
	{
		for (const auto& subState: country.getSubStates())
		{
			ownedStates.emplace(subState->getHomeStateName());
			if (subState->isCoastal())
				coastalStates.emplace(subState->getHomeStateName());
		}
	}

	// Troops from land we no longer hold muster at the capital.
	[[nodiscard]] std::string stationedIn(const std::string& stateName) const
	{
		if (ownedStates.contains(stateName))
			return stateName;
		if (ownedStates.contains(capital))
			return capital;
		return {};
	}

	int place(const V3::CombatUnit& unit)
	{
		const auto& cap = unit.conscript ? conscriptCap : barrackCap;
		auto& taken = used[{unit.stateName, unit.conscript}];
		const auto fits = cap ? std::min(unit.count, std::max(0, *cap - taken)) : unit.count;
		if (fits > 0)
		{
			placed.emplace_back(V3::CombatUnit{unit.type, unit.stateName, unit.conscript, fits});
			taken += fits;
		}
		return unit.count - fits; // what's left over
	}

	[[nodiscard]] std::vector<std::string> nearestStates(const std::string& origin) const
	{
		std::vector<std::string> nearest{origin};
		const auto& originRegion = clayManager.getStrategicRegionName(origin);
		for (const auto sameRegion: {true, false})
			for (const auto& stateName: ownedStates)
				if (stateName != origin && (clayManager.getStrategicRegionName(stateName) == originRegion) == sameRegion)
					nearest.emplace_back(stateName);
		return nearest;
	}

	// Ships berth at the nearest coast we hold, same region first. A fleet from an inland state (or an inland capital, for
	// ships of lost ports) would have no HQ and Vic3 would drop it.
	[[nodiscard]] std::string berthedIn(const std::string& stateName) const
	{
		if (stateName.empty())
			return {};
		for (const auto& candidate: nearestStates(stateName))
			if (coastalStates.contains(candidate))
				return candidate;
		return {};
	}

	[[nodiscard]] const auto& getPlaced() const { return placed; }

  private:
	const V3::ClayManager& clayManager;
	std::set<std::string> ownedStates;
	std::set<std::string> coastalStates; // Vic3 only bases a fleet in a region where we hold a coastal state.
	const std::string& capital;
	std::optional<int> barrackCap;
	std::optional<int> conscriptCap;
	std::map<std::pair<std::string, bool>, int> used; // (state, conscript) -> battalions
	std::vector<V3::CombatUnit> placed;
};

// Places scaled regiments in their states and returns what didn't fit.
std::vector<V3::CombatUnit> placeRegiments(Garrison& garrison,
	 const std::map<std::tuple<std::string, std::string, bool>, int>& scaledRegiments,
	 const mappers::UnitTypeMapper& unitTypeMapper,
	 const std::set<std::string>& techs)
{
	std::vector<V3::CombatUnit> overflow;
	for (const auto& [key, count]: scaledRegiments)
	{
		const auto& [homeState, category, levy] = key;
		const auto stateName = garrison.stationedIn(homeState);
		const auto& type = unitTypeMapper.matchUnitType(category, techs);
		if (stateName.empty() || !type)
			continue;
		const V3::CombatUnit unit{*type, stateName, levy, count};
		if (const auto leftover = garrison.place(unit); leftover > 0)
			overflow.emplace_back(V3::CombatUnit{*type, stateName, levy, leftover});
	}
	return overflow;
}

// Fits an overflowing unit into our other states, nearest first, then into the conscript pool. Returns what fits nowhere.
int rehouse(Garrison& garrison, V3::CombatUnit unit, ForceCounters& counters)
{
	const auto origin = unit.stateName;
	const auto regular = !unit.conscript;
	for (const auto conscripted: {false, true})
	{
		if (conscripted && !regular)
			break; // A levy has nowhere else to go.
		const auto asConscript = !regular || conscripted;
		unit.conscript = asConscript;
		for (const auto& stateName: garrison.nearestStates(origin))
		{
			if (unit.count == 0)
				break;
			unit.stateName = stateName;
			const auto before = unit.count;
			unit.count = garrison.place(unit);
			if (conscripted)
				counters.conscripted += before - unit.count;
			else if (stateName != origin)
				counters.moved += before - unit.count;
		}
		if (unit.count == 0)
			break;
	}
	return unit.count;
}

std::map<std::string, V3::MilitaryFormation> formArmies(const std::vector<V3::CombatUnit>& placed, const V3::ClayManager& clayManager, ForceCounters& counters)
{
	std::map<std::string, V3::MilitaryFormation> armies; // by hq region
	for (const auto& unit: placed)
	{
		const auto& region = clayManager.getStrategicRegionName(unit.stateName);
		if (!region)
			continue;
		auto& army = armies[*region];
		army.hqRegion = *region;
		const auto unitItr = std::ranges::find_if(army.combatUnits, [&](const auto& other) {
			return other.type == unit.type && other.stateName == unit.stateName && other.conscript == unit.conscript;
		});
		if (unitItr != army.combatUnits.end())
			unitItr->count += unit.count;
		else
			army.combatUnits.emplace_back(unit);
		counters.battalions += unit.count;
	}
	return armies;
}

// Nothing if the fleet has no ships or no HQ.
std::optional<V3::MilitaryFormation> formFleet(const Garrison& garrison,
	 const std::map<std::pair<std::string, std::string>, int>& scaledShips,
	 const mappers::UnitTypeMapper& unitTypeMapper,
	 const std::set<std::string>& techs,
	 const V3::ClayManager& clayManager,
	 ForceCounters& counters)
{
	V3::MilitaryFormation fleet;
	fleet.fleet = true;
	std::map<std::string, int> shipsByState;
	for (const auto& [key, count]: scaledShips)
	{
		const auto& [homeState, category] = key;
		const auto& type = unitTypeMapper.matchUnitType(category, techs);
		const auto stateName = garrison.berthedIn(garrison.stationedIn(homeState));
		if (!type)
			continue;
		if (stateName.empty())
		{
			counters.landlocked += count;
			continue;
		}
		fleet.ships[*type] += count;
		shipsByState[stateName] += count;
		counters.ships += count;
	}
	// The fleet sits where most of its ships came from.
	if (const auto& home = std::ranges::max_element(shipsByState,
			  {},
			  [](const auto& entry) {
				  return entry.second;
			  });
		 home != shipsByState.end())
		if (const auto& region = clayManager.getStrategicRegionName(home->first); region)
			fleet.hqRegion = *region;
	if (fleet.ships.empty() || fleet.hqRegion.empty())
		return std::nullopt;
	return fleet;
}
} // namespace

// What the army law allows of a building in every state. Nothing if no law of ours says, and then there's nothing to hold us back.
std::optional<int> V3::MilitaryManager::getLawCap(const V3::Country& country, const std::string& building, const std::map<std::string, V3::Law>& lawsMap)
{
	std::optional<int> cap;
	for (const auto& law: country.getProcessedData().laws)
		if (const auto& itr = lawsMap.find(law); itr != lawsMap.end() && itr->second.maxBuildingLevels.contains(building))
			cap = cap.value_or(0) + itr->second.maxBuildingLevels.at(building);
	return cap;
}

void V3::MilitaryManager::countVanillaForces(const commonItems::ModFilesystem& modFS)
{
	for (const auto& file: modFS.GetAllFilesInFolder("common/history/military_formations"))
	{
		if (file.extension() != ".txt")
			continue;
		std::ifstream theStream(file);
		countVanillaForces(theStream);
	}
	Log(LogLevel::Info) << "<> Vanilla fields " << vanillaBattalions << " battalions and " << vanillaShips << " ships.";
}

void V3::MilitaryManager::countVanillaForces(std::istream& theStream)
{
	std::stringstream buffer;
	buffer << theStream.rdbuf();
	const auto text = stripComments(buffer.str());
	vanillaBattalions += sumBlocks(text, "combat_unit");
	vanillaShips += sumBlocks(text, "ship") + sumBlocks(text, "create_ship");
}

void V3::MilitaryManager::convertForces(const EU5::World& sourceWorld,
	 const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const ClayManager& clayManager,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::UnitTypeMapper& unitTypeMapper,
	 const std::map<std::string, Law>& lawsMap)
{
	Log(LogLevel::Info) << "-> Raising Armies and Fleets.";
	regiments.clear();
	ships.clear();

	std::map<std::string, std::shared_ptr<Country>> countriesBySource;
	for (const auto& country: countries | std::views::values)
		if (country->getSourceCountry())
			countriesBySource.emplace(country->getSourceCountry()->getTag(), country);

	std::map<int, std::string> homeStates;
	for (const auto& subunit: sourceWorld.getSubunitManager().getSubunits() | std::views::values)
	{
		const auto& category = sourceWorld.getUnitTypeLoader().getCategory(subunit->getType());
		if (!category || !unitTypeMapper.getMappings().contains(*category))
			continue; // wagon trains and such.
		const auto& owner = sourceWorld.getCountryManager().getCountry(*subunit->getOwnerID());
		if (!owner || !countriesBySource.contains(owner->getTag()))
			continue;
		const auto& tag = countriesBySource.at(owner->getTag())->getTag();
		const auto stateName = findHomeState(homeStates, subunit->getHomeID(), sourceWorld, provinceMapper, clayManager);
		if (sourceWorld.getUnitTypeLoader().isNavalCategory(*category))
			addShips(tag, stateName, *category, 1);
		else
			addRegiments(tag, stateName, *category, subunit->isLevy(), subunit->getStrength());
	}
	raiseForces(countries, clayManager, unitTypeMapper, lawsMap);
}

void V3::MilitaryManager::addRegiments(const std::string& tag,
	 const std::string& stateName,
	 const std::string& category,
	 const bool levy,
	 const double strength)
{
	regiments[tag][{stateName, category, levy}] += strength;
}

void V3::MilitaryManager::addShips(const std::string& tag, const std::string& stateName, const std::string& category, const int count)
{
	ships[tag][{stateName, category}] += count;
}

void V3::MilitaryManager::sumForces(const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	eu5Strength = 0;
	eu5Ships = 0;
	for (const auto& [tag, country]: countries)
	{
		if (country->getSubStates().empty())
			continue;
		if (const auto& itr = regiments.find(tag); itr != regiments.end())
			for (const auto strength: itr->second | std::views::values)
				eu5Strength += strength;
		if (const auto& itr = ships.find(tag); itr != ships.end())
			for (const auto count: itr->second | std::views::values)
				eu5Ships += count;
	}
}

void V3::MilitaryManager::raiseForces(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const ClayManager& clayManager,
	 const mappers::UnitTypeMapper& unitTypeMapper,
	 const std::map<std::string, Law>& lawsMap)
{
	formations.clear();
	sumForces(countries);
	const auto armyRatio = eu5Strength > 0 ? vanillaBattalions / eu5Strength : 0.0;
	const auto navyRatio = eu5Ships > 0 ? static_cast<double>(vanillaShips) / eu5Ships : 0.0;
	Log(LogLevel::Info) << "<> EU5 fields regiments of total strength " << eu5Strength << " and " << eu5Ships << " ships, for " << armyRatio
							  << " battalions per strength and " << navyRatio << " ships per ship.";

	ForceCounters counters;
	for (const auto& [tag, country]: countries)
	{
		if (country->getSubStates().empty() || (!regiments.contains(tag) && !ships.contains(tag)))
			continue;
		const auto barrackCap = getLawCap(*country, "building_barrack", lawsMap);
		const auto conscriptCap = getLawCap(*country, "building_conscription_center", lawsMap);
		Garrison garrison(*country, clayManager, barrackCap, conscriptCap);
		const auto& techs = country->getProcessedData().techs;

		if (regiments.contains(tag))
			for (const auto& unit: placeRegiments(garrison, scale(regiments.at(tag), armyRatio), unitTypeMapper, techs))
				counters.dropped += rehouse(garrison, unit, counters);

		for (const auto& army: formArmies(garrison.getPlaced(), clayManager, counters) | std::views::values)
			formations[tag].emplace_back(army);

		if (ships.contains(tag))
			if (const auto& fleet = formFleet(garrison, scale(ships.at(tag), navyRatio), unitTypeMapper, techs, clayManager, counters); fleet)
				formations[tag].emplace_back(*fleet);
	}
	Log(LogLevel::Info) << "<> Raised " << counters.battalions << " battalions and " << counters.ships << " ships for " << formations.size() << " countries.";
	Log(LogLevel::Info) << "<> Barracks were full for " << counters.moved + counters.conscripted + counters.dropped << " battalions: " << counters.moved
							  << " moved to other states, " << counters.conscripted << " made conscripts, " << counters.dropped << " fit nowhere.";
	if (counters.landlocked > 0)
		Log(LogLevel::Info) << "<> " << counters.landlocked << " ships were disbanded, their countries hold no coast.";
}
