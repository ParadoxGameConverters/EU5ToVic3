#include "ClayManager.h"
#include "CountryMapper/CountryMapper.h"
#include "Loaders/GeographicRegionLoader/GeographicRegion.h"
#include "Loaders/GeographicRegionLoader/GeographicRegionLoader.h"
#include "Loaders/StateLoader/StateLoader.h"
#include "Loaders/SuperRegionLoader/SuperRegionLoader.h"
#include "Loaders/SuperRegionLoader/V3Region.h"
#include "Loaders/SuperRegionLoader/V3SuperRegion.h"
#include "Loaders/TerrainLoader/TerrainLoader.h"
#include "Loaders/VanillaStateLoader/VanillaStateLoader.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "State/Chunk.h"
#include "State/Province.h"
#include "State/State.h"
#include "State/SubState.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>

void V3::ClayManager::initializeVanillaStates(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Initializing Vanilla States and Provinces.";
	StateLoader stateLoader;
	stateLoader.loadStates(modFS);
	states = stateLoader.getStates();
	for (const auto& state: states | std::views::values)
	{
		for (const auto& provinceID: state->getProvinces() | std::views::keys)
			provincesToStates.emplace(provinceID, state);
		if (state->getID() > 0)
			stateIDs.emplace(state->getID(), state->getName());
	}
	Log(LogLevel::Info) << "<> " << states.size() << " states loaded with " << provincesToStates.size() << " provinces inside.";
}

void V3::ClayManager::loadTerrainsIntoProvinces(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading Terrains into Provinces.";
	TerrainLoader terrainLoader;
	terrainLoader.loadTerrains(modFS);
	const auto& terrains = terrainLoader.getTerrains();
	for (const auto& state: states | std::views::values)
	{
		for (const auto& [provinceName, province]: state->getProvinces())
		{
			if (terrains.contains(provinceName))
			{
				const auto& terrain = terrains.at(provinceName);
				province->setTerrain(terrain);
				if (terrain == "ocean")
					province->setSea();
				else if (terrain == "lakes")
					province->setLake();
			}
			else
			{
				Log(LogLevel::Warning) << "Terrain for province " << provinceName << " cannot be found.";
			}
		}

		// deal with coastals.
		if (state->getNavalExitID() > 0 && stateIDs.contains(state->getNavalExitID()))
		{
			const auto& seaState = states.at(stateIDs.at(state->getNavalExitID()));
			const auto& seaProvinces = seaState->getProvinces();
			for (const auto& seaProvinceID: seaProvinces | std::views::keys)
			{
				auto seaProvinceNeighbors = coastalMapper.getAdjacencies(seaProvinceID); // neighbors of that province in that sea.
				for (const auto& [provinceID, province]: state->getProvinces())
				{
					if (seaProvinceNeighbors.contains(provinceID))
						province->setCoastal(); // this province is a direct physical neighbor to a sea province that our state has naval exit towards.
				}
			}
		}
	}
}

void V3::ClayManager::initializeSuperRegions(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Initializing Regions and Superregions.";
	SuperRegionLoader superRegionLoader;
	superRegionLoader.loadSuperRegions(modFS);
	superRegions = superRegionLoader.getSuperRegions();

	const auto regionCount = std::accumulate(superRegions.begin(), superRegions.end(), 0, [](int sum, const auto& superRegion) {
		return sum + static_cast<int>(superRegion.second->getRegions().size());
	});
	Log(LogLevel::Info) << "<> " << superRegions.size() << " superregions loaded with " << regionCount << " regions inside.";

	// Superregions stay what they always were - strategic_regions files - since those still partition the world cleanly. Geographic
	// regions (geographic_region_europe and friends) look like better continents but they overlap (old_world, russian_eurasia) and
	// leave holes (central america is in neither north_america nor south_america), so they ride along as regions instead.
	GeographicRegionLoader geographicRegionLoader;
	geographicRegionLoader.loadGeographicRegions(modFS);
	geographicRegions = geographicRegionLoader.getGeographicRegions();
	Log(LogLevel::Info) << "<> " << geographicRegions.size() << " geographic regions loaded.";
}

void V3::ClayManager::loadStatesIntoSuperRegions()
{
	Log(LogLevel::Info) << "-> Loading States into Regions.";
	for (const auto& superRegion: superRegions | std::views::values)
		for (const auto& region: superRegion->getRegions() | std::views::values)
		{
			std::map<std::string, std::shared_ptr<State>> theStates;
			for (const auto& stateName: region->getStates() | std::views::keys)
				if (states.contains(stateName))
					theStates.emplace(stateName, states.at(stateName));
				else
					Log(LogLevel::Warning) << "Attempting to assign state " << stateName << " which doesn't exist to region " << region->getName() << "!";
			region->replaceStates(theStates);
		}

	loadStatesIntoGeographicRegions();
	catalogueRegionNames();
	catalogueParentRegions();
	Log(LogLevel::Info) << "<> " << regionNames.size() << " region names and aliases are now recognized.";
}

void V3::ClayManager::loadStatesIntoGeographicRegions()
{
	for (const auto& geographicRegion: geographicRegions | std::views::values)
	{
		std::map<std::string, std::shared_ptr<State>> theStates;

		for (const auto& strategicRegionName: geographicRegion->getStrategicRegions())
		{
			std::shared_ptr<Region> strategicRegion;
			for (const auto& superRegion: superRegions | std::views::values)
				if (superRegion->containsRegion(strategicRegionName))
					strategicRegion = superRegion->getRegions().at(strategicRegionName);

			if (!strategicRegion)
			{
				// Most likely a strategic region that got commented out in a patch, like region_france did. Nothing we can do about it.
				Log(LogLevel::Warning) << "Geographic region " << geographicRegion->getName() << " references strategic region " << strategicRegionName
											  << " which doesn't exist! Skipping it.";
				continue;
			}
			theStates.insert(strategicRegion->getStates().begin(), strategicRegion->getStates().end());
		}

		for (const auto& stateName: geographicRegion->getStateRegions())
			if (states.contains(stateName))
				theStates.emplace(stateName, states.at(stateName));
			else
				Log(LogLevel::Warning) << "Attempting to assign state " << stateName << " which doesn't exist to geographic region " << geographicRegion->getName()
											  << "!";

		geographicRegion->replaceStates(theStates);
	}
}

void V3::ClayManager::catalogueRegionNames()
{
	// We file every name a configurable might use for a region, in order of precedence. First come, first served, so when a name means
	// two things (finland is both a short_key and the remains of region_finland), the more specific, modern meaning wins.
	regionNames.clear();
	regionStateNames.clear();

	// 1. States are regions of themselves.
	for (const auto& stateName: states | std::views::keys)
		registerRegionName(stateName, stateName, {stateName});

	// 2. Strategic regions that are still alive.
	for (const auto& superRegion: superRegions | std::views::values)
		for (const auto& [regionName, region]: superRegion->getRegions())
			registerRegionName(regionName, regionName, getStateNames(region->getStates()));

	// 3. Geographic regions by full key, then 4. by short_key.
	for (const auto& [regionName, geographicRegion]: geographicRegions)
		registerRegionName(regionName, regionName, getStateNames(geographicRegion->getStates()));
	for (const auto& [regionName, geographicRegion]: geographicRegions)
		registerRegionName(geographicRegion->getShortKey(), regionName, getStateNames(geographicRegion->getStates()));

	catalogueLegacyRegionNames();

	// 6. And superregions, the strategic_regions files themselves.
	for (const auto& [superRegionName, superRegion]: superRegions)
	{
		std::set<std::string> stateNames;
		for (const auto& region: superRegion->getRegions() | std::views::values)
			for (const auto& stateName: region->getStates() | std::views::keys)
				stateNames.emplace(stateName);
		registerRegionName(superRegionName, superRegionName, stateNames);
	}
}

void V3::ClayManager::catalogueLegacyRegionNames()
{
	// 5. Legacy aliases. A configurable saying region_france (or just france) means the old strategic region, which now lives on as
	// geographic_region_france_old. Failing that we take a same-named geographic region, and failing that a strategic region.
	for (const auto& [regionName, geographicRegion]: geographicRegions)
		if (const auto& base = stripPrefix(regionName, "geographic_region_"); base && base->ends_with("_old") && base->size() > 4)
		{
			const auto legacyName = base->substr(0, base->size() - 4);
			registerRegionName("region_" + legacyName, regionName, getStateNames(geographicRegion->getStates()));
			registerRegionName(legacyName, regionName, getStateNames(geographicRegion->getStates()));
		}
	for (const auto& [regionName, geographicRegion]: geographicRegions)
		if (const auto& base = stripPrefix(regionName, "geographic_region_"); base && !base->ends_with("_old"))
		{
			registerRegionName("region_" + *base, regionName, getStateNames(geographicRegion->getStates()));
			registerRegionName(*base, regionName, getStateNames(geographicRegion->getStates()));
		}
	for (const auto& superRegion: superRegions | std::views::values)
		for (const auto& [regionName, region]: superRegion->getRegions())
			if (const auto& base = stripPrefix(regionName, "region_"); base)
				registerRegionName(*base, regionName, getStateNames(region->getStates()));
}

void V3::ClayManager::registerRegionName(const std::string& name, const std::string& canonicalName, const std::set<std::string>& stateNames)
{
	if (name.empty())
		return;
	regionNames.emplace(name, canonicalName);
	regionStateNames.emplace(canonicalName, stateNames);
}

std::set<std::string> V3::ClayManager::getStateNames(const std::map<std::string, std::shared_ptr<State>>& theStates)
{
	std::set<std::string> stateNames;
	for (const auto& stateName: theStates | std::views::keys)
		stateNames.emplace(stateName);
	return stateNames;
}

std::optional<std::string> V3::ClayManager::stripPrefix(const std::string& name, const std::string& prefix)
{
	if (!name.starts_with(prefix) || name.size() == prefix.size())
		return std::nullopt;
	return name.substr(prefix.size());
}

void V3::ClayManager::catalogueParentRegions()
{
	// A state's parent region is what we compare when asking "is this state near the capital?" (incorporation, treaty ports, manifest
	// destiny). For that we want regions that partition the map at the classic size. Active strategic regions are now continent-sized
	// (region_western_europe spans London to Strasbourg), so we prefer the old ones preserved as geographic_region_x_old. Those cover only
	// the strategic regions Paradox actually merged, so everything else falls back to its (unchanged) strategic region.
	parentRegionNames.clear();
	strategicRegionNames.clear();
	stateSuperRegions.clear();
	for (const auto& [superRegionName, superRegion]: superRegions)
		for (const auto& [regionName, region]: superRegion->getRegions())
			for (const auto& stateName: region->getStates() | std::views::keys)
			{
				parentRegionNames.emplace(stateName, regionName);
				strategicRegionNames.emplace(stateName, regionName);
				stateSuperRegions.emplace(stateName, superRegion); // Secret goals ask this a million times. Better have it handy.
			}

	std::map<std::string, std::shared_ptr<GeographicRegion>> legacyRegions; // state -> smallest _old region holding it, should mods overlap them.
	for (const auto& [regionName, geographicRegion]: geographicRegions)
	{
		if (!regionName.ends_with("_old"))
			continue;
		for (const auto& stateName: geographicRegion->getStates() | std::views::keys)
			if (!legacyRegions.contains(stateName) || legacyRegions.at(stateName)->getStates().size() > geographicRegion->getStates().size())
				legacyRegions[stateName] = geographicRegion;
	}
	for (const auto& [stateName, geographicRegion]: legacyRegions)
		parentRegionNames[stateName] = geographicRegion->getName();
}

void V3::ClayManager::generateChunks(const mappers::ProvinceMapper& provinceMapper, const EU5::ProvinceManager& provinceManager)
{
	Log(LogLevel::Info) << "-> Generating Clay Chunks.";

	const auto& allLocations = provinceManager.getAllLocations();
	std::set<std::string> processedEU5Locations;
	std::set<std::string> processedV3IDs;

	// We're rolling across EU5's locations and assigning them to chunks. We'll deal with ownership later as ownership can be shared or missing.
	for (const auto& locationName: allLocations | std::views::keys)
	{
		if (processedEU5Locations.contains(locationName))
			continue; // We already grabbed this location earlier in some other mapping. Skip.

		const auto* v3provinceIDs = provinceMapper.getV3ProvincesPtr(locationName);
		if (!v3provinceIDs || v3provinceIDs->empty())
			continue; // This location is mapped into nothing. Skip.

		const auto* eu5LocationNames = provinceMapper.getEU5LocationsPtr(v3provinceIDs->front());
		if (!eu5LocationNames || eu5LocationNames->empty())
			continue;
		auto chunk = std::make_shared<Chunk>();

		addChunkSourceLocations(*chunk, *eu5LocationNames, provinceManager, processedEU5Locations);
		// If no viable sources survive, bail on this chunk.
		if (chunk->getSourceProvinceData().empty())
			continue;

		addChunkProvinces(*chunk, *v3provinceIDs, processedV3IDs);
		// If we don't have a single target province, bail on this chunk.
		if (chunk->getProvinces().empty())
			continue;

		// Store the chunk and move on.
		chunks.push_back(chunk);
	}
	Log(LogLevel::Info) << "<> Generated " << chunks.size() << " Clay Chunks.";
}

void V3::ClayManager::addChunkSourceLocations(Chunk& chunk,
	 const std::vector<std::string>& eu5LocationNames,
	 const EU5::ProvinceManager& provinceManager,
	 std::set<std::string>& processedEU5Locations)
{
	const auto& allLocations = provinceManager.getAllLocations();

	// Sum the total weight of incoming locations. A location weighs as much as its people; one without people weighs nothing.
	double totalWeight = 0;
	for (const auto& eu5LocationName: eu5LocationNames)
		if (const auto sourceLocation = allLocations.find(eu5LocationName); sourceLocation != allLocations.end() && sourceLocation->second)
			totalWeight += sourceLocation->second->getPopulation();

	// If all incoming locations were wastelands, which is ok, sum is 0, and outgoing factors will also be 0,
	// which is again ok as wastelands don't carry ANY data.
	if (totalWeight == 0.0)
		totalWeight = 1;

	// Mark source locations for data transfer.
	for (const auto& eu5LocationName: eu5LocationNames)
	{
		if (const auto sourceLocation = allLocations.find(eu5LocationName); sourceLocation != allLocations.end() && sourceLocation->second)
		{
			const auto sourceWeight = sourceLocation->second->getPopulation();
			chunk.addSourceProvinceData(*sourceLocation->second, sourceWeight / totalWeight);
		}
		else if (!provinceManager.getSeenLocations().contains(eu5LocationName))
		{
			// Locations the game knows of but the save carries no data for (lakes, impassables and such) are silently skipped.
			// Whatever remains is an error, mismap, a renamed location or a location of a mod no longer present.
			Log(LogLevel::Warning) << "Existing provinceMapper mapping for eu5 location " << eu5LocationName << " has no match in the save! Skipping.";
		}
		processedEU5Locations.emplace(eu5LocationName);
	}
}

void V3::ClayManager::addChunkProvinces(Chunk& chunk, const std::vector<std::string>& v3provinceIDs, std::set<std::string>& processedV3IDs) const
{
	// Shove all vic3 provinces into the chunk
	for (const auto& v3provinceID: v3provinceIDs)
	{
		if (processedV3IDs.contains(v3provinceID))
			continue; // We already grabbed this province earlier in some other mapping. Skip.

		if (!provincesToStates.contains(v3provinceID) || !provincesToStates.at(v3provinceID)->containsProvince(v3provinceID))
		{
			Log(LogLevel::Warning) << "Existing provinceMapper mapping for V3 province " << v3provinceID << " has no match in reality. Skipping.";
			continue;
		}
		const auto& state = provincesToStates.at(v3provinceID);
		const auto& v3Province = state->getProvince(v3provinceID);
		if (!v3Province) // ID is known but it's not initialized? This is a problem, likely due to some corruption.
		{
			processedV3IDs.emplace(v3provinceID);
			continue; // bail.
		}
		chunk.addProvince(std::pair(v3provinceID, v3Province));

		// And file.
		processedV3IDs.emplace(v3provinceID);
	}
}

void V3::ClayManager::unDisputeChunkOwnership(const SourceOwners& sourceCountries)
{
	Log(LogLevel::Info) << "-> Untangling chunk ownerships.";

	// Raw chunks can link to source locations of several owners. Entire chunk goes to the owner with most source location weight (population).
	// Note: This may lead to loss of actual (not historical) capitals, but this is always a risk with N-to-X mappings.
	// We'd let the chunks do this themselves, but we want to immediately filter out all sea chunks and random corruption.

	std::vector<std::shared_ptr<Chunk>> filteredChunks;

	for (const auto& chunk: chunks)
	{
		auto ownerWeights = chunk->calcOwnerWeights();

		// did we get anything? anyone?
		if (ownerWeights.empty())
		{
			// There were no owners to the locations (possibly sea zones or wastelands).
			// If sea zones, drop the chunk
			if (chunk->isSea())
				continue;

			// Otherwise, we have an unowned chunk. Technically, unowned chunk doesn't have disputed ownership. Success!
			filteredChunks.push_back(chunk);
			continue;
		}

		const auto newOwner = std::max_element(ownerWeights.begin(), ownerWeights.end(), [](std::pair<std::string, double> a, std::pair<std::string, double> b) {
			return a.second < b.second;
		});

		// Does that owner even exist?
		if (!sourceCountries.contains(newOwner->first))
		{
			// Interesting! Resolve dispute by making it unowned.
			filteredChunks.push_back(chunk);
			Log(LogLevel::Warning) << "Chunk owner " << newOwner->first << " is invalid. Dropping chunk ownership.";
			continue;
		}
		// Sanity check
		if (!sourceCountries.at(newOwner->first))
		{
			filteredChunks.push_back(chunk);
			Log(LogLevel::Warning) << "Chunk owner " << newOwner->first << " is not initialized. Dropping chunk ownership.";
			continue;
		}

		chunk->setSourceOwnerTag(newOwner->first);

		// is this by any chance a capital of owner?
		if (chunk->getKnownCapitals().contains(newOwner->first))
			chunk->setCapital();

		filteredChunks.push_back(chunk);
	}
	chunks.swap(filteredChunks);
	Log(LogLevel::Info) << "<> Untangled chunk ownerships, " << chunks.size() << " of " << filteredChunks.size() << " remain.";
}

void V3::ClayManager::splitChunksIntoSubStates()
{
	Log(LogLevel::Info) << "-> Distributing Clay across Substates.";

	// Every chunk can map to to a number of substates. We'll now transfer provinces and sourceProvince metadata from a chunk according
	// to their geographical State and create substates. Every substate must belong to a single owner - or no owner - same as chunks.
	// Weighted sourceProvince data is also copied and *further* weighted, according to the size of substates in regrads to the original
	// chunk... and potentially other factors.

	for (const auto& chunk: chunks)
	{
		// split chunk into substates
		auto generatedSubStates = chunkToSubStatesTransferFunction(chunk);

		// and file them.
		substates.insert(substates.end(), generatedSubStates.begin(), generatedSubStates.end());
	}

	Log(LogLevel::Info) << "<> Substates organized, " << substates.size() << " produced.";
}

std::vector<std::shared_ptr<V3::SubState>> V3::ClayManager::chunkToSubStatesTransferFunction(const std::shared_ptr<Chunk>& chunk) const
{
	/*
	 * This function uses several factors, all of which are debatable and moddable later. Of note is:
	 * subStateSizeFactor - how much of a chunk's original metadata (weight, people) the substate takes when it's split
	 * TODO: This should be modded by something more intelligent than raw province count comparison.
	 */

	// prep info
	const double totalChunkWeight = chunk->getTotalSourceProvinceWeight();
	const double provincesCount = static_cast<double>(chunk->getProvinces().size());
	const auto sortedProvinces = sortChunkProvincesIntoStates(chunk);

	// build substates
	auto generatedSubStates = buildSubStates(sortedProvinces);

	// update substates with metadata
	std::shared_ptr<SubState> largestSubState;
	double largestSubStateWeight = 0;
	for (const auto& subState: generatedSubStates)
	{
		// for now, this is the simplest we can do. substateFactor is literally the amount of provinces / total provinces
		// TODO: REFINE LATER WITH PRIME LAND, IMPASSABLES AND WHATEVER.
		const double subStateSizeFactor = static_cast<double>(subState->getProvinces().size()) / provincesCount;

		// substate weight is an *outwardly* factor, when comparing the impact of that substate's metadata against all other
		// substates in the same state - or superregion.
		const double subStateWeight = totalChunkWeight * subStateSizeFactor;

		// we need to return to the largest substate later to set a capital.
		// TODO: Use landshare - set it up immediately after all substates are in place after shoving all remaining land into substates.
		if (subStateWeight > largestSubStateWeight)
		{
			largestSubStateWeight = subStateWeight;
			largestSubState = subState;
		}

		// This here is an *inwardly* factor - we scale chunk's metadata according to the size of our substate, so we'd receive
		// fewer factories etc. EU5 people get split the same way: a location spread across two states leaves a part of its
		// population in each, proportional to the provinces each state got.
		std::vector<std::pair<SourceProvinceData, double>> additionallyWeightedSourceProvinceData;
		for (const auto& [data, weight]: chunk->getSourceProvinceData())
		{
			auto scaledData = data;
			for (auto& pop: scaledData.pops)
				pop.setSize(pop.getSize() * subStateSizeFactor);
			additionallyWeightedSourceProvinceData.push_back(std::pair(scaledData, weight * subStateSizeFactor));
		}

		// file!
		subState->setWeight(subStateWeight);
		subState->setSourceProvinceData(additionallyWeightedSourceProvinceData);
		if (chunk->getSourceOwnerTag())
			subState->setSourceOwnerTag(*chunk->getSourceOwnerTag());
	}

	if (largestSubState)
	{
		if (chunk->isCapital())
			largestSubState->setCapital();
		// Also store historical capital info for eu5 countries. Relevant for dead eu5 countries.
		largestSubState->addHistoricalCapitals(chunk->getKnownCapitals());
	}

	return generatedSubStates;
}

V3::StateToProvinceMap V3::ClayManager::sortChunkProvincesIntoStates(const std::shared_ptr<Chunk>& chunk) const
{
	StateToProvinceMap stateProvinces;

	// shove the provinces into baskets
	for (const auto& [provinceName, province]: chunk->getProvinces())
	{
		if (!provincesToStates.contains(provinceName))
		{
			// We should have filtered all unviable provinces already when generating chunks, but better safe than sorry.
			Log(LogLevel::Warning) << "Filtering province " << provinceName << " failed as it belongs to no state. Skipping.";
			continue;
		}
		const auto& stateName = provincesToStates.at(provinceName)->getName();
		if (!stateProvinces.contains(stateName))
			stateProvinces.emplace(stateName, ProvinceMap{});
		stateProvinces.at(stateName).emplace(provinceName, province);
	}
	return stateProvinces;
}

std::vector<std::shared_ptr<V3::SubState>> V3::ClayManager::buildSubStates(const StateToProvinceMap& stateProvinceMap) const
{
	std::vector<std::shared_ptr<SubState>> subStates;

	for (const auto& [stateName, provinces]: stateProvinceMap)
	{
		if (provinces.empty())
			continue; // Unsure how this could happen, but sure, skip this substate.

		if (!states.contains(stateName))
		{
			// wtf, should never happen.
			Log(LogLevel::Error) << "Attempting to create a substate in " << stateName << " which does't exist?! Bailing on this clay!";
			continue;
		}
		// Should be ok now.
		subStates.push_back(std::make_shared<SubState>(states.at(stateName), provinces));
	}

	return subStates;
}

void V3::ClayManager::assignSubStateOwnership(const std::map<std::string, std::shared_ptr<Country>>& countries, const mappers::CountryMapper& countryMapper)
{
	Log(LogLevel::Info) << "-> Assigning substates to countries.";
	std::vector<std::shared_ptr<SubState>> filteredSubstates;

	for (const auto& substate: substates)
	{
		// Unowned substates don't go to any country. Vanilla and Decentralized World will decide who rules that land, but the people
		// living there are EU5's, so we park them aside until we know whose they are (see transferUnownedPeople).
		if (!substate->getSourceOwnerTag())
		{
			if (!substate->getSourceProvinceData().empty() && !substate->getHomeState()->isSea() && !substate->getHomeState()->isLake())
				unownedSubStates.push_back(substate);
			continue;
		}

		// Why is this even here... people with consoles.
		if (substate->getHomeState()->isSea() || substate->getHomeState()->isLake())
		{
			substate->setOwner(nullptr); // You really don't have an owner. You're a sea.
			continue;
		}

		// all the rest must have an owner and that owner must be able to map properly.
		auto eu5tag = substate->getSourceOwnerTag();
		if (!eu5tag || eu5tag->empty())
		{
			Log(LogLevel::Warning) << "Substate belonging to EU5 country which we know nothing about? Ditching.";
			continue;
		}

		assignMappedOwner(substate, *eu5tag, countries, countryMapper, filteredSubstates);
		linkOtherCores(substate, *eu5tag, countries, countryMapper);
	}

	substates.swap(filteredSubstates);

	Log(LogLevel::Info) << "<> " << substates.size() << " substates assigned. " << filteredSubstates.size() - substates.size() << " substates ditched, "
							  << unownedSubStates.size() << " of them unowned and parked.";
}

void V3::ClayManager::assignMappedOwner(const std::shared_ptr<SubState>& substate,
	 const std::string& eu5tag,
	 const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const mappers::CountryMapper& countryMapper,
	 std::vector<std::shared_ptr<SubState>>& filteredSubstates)
{
	auto v3tag = countryMapper.getV3Tag(eu5tag);
	if (v3tag && countries.contains(*v3tag) && countries.at(*v3tag))
	{
		const auto& owner = countries.at(*v3tag);
		substate->setOwner(owner);
		owner->addSubState(substate);
		filteredSubstates.push_back(substate);
		substate->getHomeState()->addSubState(substate);
	}
	else
	{
		// We're ditching substates of countries we haven't imported. Unsure how that'd happen but ok.
		Log(LogLevel::Warning) << "Substate belonging to EU5 " << eu5tag << " hasn't been mapped over? Ditching.";
	}
}

void V3::ClayManager::linkOtherCores(const std::shared_ptr<SubState>& substate,
	 const std::string& eu5tag,
	 const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const mappers::CountryMapper& countryMapper)
{
	// Now for all *other* cores link to countries regardless of ownership, so we may create releasables and claims.
	for (const auto& spData: substate->getSourceProvinceData() | std::views::keys)
		for (const auto& core: spData.cores)
		{
			if (core == eu5tag)
				continue;
			const auto& coreTag = countryMapper.getV3Tag(core);
			if (!coreTag || !countries.contains(*coreTag) || !countries.at(*coreTag))
			{
				// country has been ditched by EU5World. All good.
				continue;
			}
			const auto& coreOwner = countries.at(*coreTag);
			coreOwner->addUnownedCoreSubState(substate);
			substate->addClaim(*coreTag);
		}
}

void V3::ClayManager::transferUnownedPeople()
{
	Log(LogLevel::Info) << "-> Moving EU5 people of unowned land into their new substates.";

	/* EU5 land nobody owns isn't empty. Tribesmen, uncolonized natives, people in the hills between two kingdoms - they're all in the save.
	 * Vanilla and Decentralized World decided who owns that land now (or we shoved it into substates for generated countries), but the
	 * people are still EU5's. So every substate that came from outside EU5 takes in the EU5 people of the parked unowned substates it
	 * overlaps, a share for every province it took over. Only where EU5 has no one do vanilla and DW people stay.
	 */

	auto counter = 0;
	auto emptyCounter = 0;
	double people = 0;
	for (const auto& parkedSubState: unownedSubStates)
	{
		const auto& state = parkedSubState->getHomeState();
		if (!state || parkedSubState->getProvinces().empty())
			continue;
		spreadParkedPeople(parkedSubState, people);
	}

	dropVanillaPeople(counter, emptyCounter);
	for (const auto& state: states | std::views::values)
		for (const auto& subState: state->getSubStates())
			if (!subState->isVanillaSubState() && !subState->getSourceOwnerTag() && hasPeople(*subState))
				++counter;

	Log(LogLevel::Info) << "<> " << counter << " substates on EU5-unowned land took in " << people << "k EU5 people, " << emptyCounter
							  << " found nobody there and keep their own.";
}

void V3::ClayManager::dropVanillaPeople(int& counter, int& emptyCounter) const
{
	// Those who took in anyone at all set aside the people they brought along from vanilla or DW. Population generation will fill them
	// up with EU5's people instead, or bring them back should EU5's come to nobody. Those who took in only empty land keep theirs.
	for (const auto& subState: substates)
	{
		if (!subState->isVanillaSubState() || subState->getSourceProvinceData().empty())
			continue;
		if (hasPeople(*subState))
		{
			subState->setAsideImportedPops();
			++counter;
		}
		else
			++emptyCounter;
	}
}

void V3::ClayManager::spreadParkedPeople(const std::shared_ptr<SubState>& parkedSubState, double& people)
{
	const auto parkedProvinceCount = static_cast<double>(parkedSubState->getProvinces().size());

	for (const auto& subState: parkedSubState->getHomeState()->getSubStates())
	{
		// EU5 substates have their own people. Those that already took someone in may take more, from another parked substate.
		if (!subState->isVanillaSubState() && subState->getSourceOwnerTag())
			continue;

		const auto overlap = std::ranges::count_if(subState->getProvinces() | std::views::keys, [&parkedSubState](const auto& provinceID) {
			return parkedSubState->getProvinces().contains(provinceID);
		});
		if (overlap == 0)
			continue;

		// Same as splitting chunks: a share of people for a share of provinces.
		people += takeInPeople(*parkedSubState, *subState, static_cast<double>(overlap) / parkedProvinceCount);
	}
}

double V3::ClayManager::takeInPeople(const SubState& parkedSubState, SubState& subState, const double share)
{
	double people = 0;
	auto sourceData = subState.getSourceProvinceData();
	double weight = subState.getWeight().value_or(0);
	for (const auto& [data, dataWeight]: parkedSubState.getSourceProvinceData())
	{
		auto scaledData = data;
		for (auto& pop: scaledData.pops)
		{
			pop.setSize(pop.getSize() * share);
			people += pop.getSize();
		}
		sourceData.emplace_back(scaledData, dataWeight * share);
		weight += dataWeight * share;
	}
	subState.setSourceProvinceData(sourceData);
	subState.setWeight(weight);
	return people;
}

bool V3::ClayManager::hasPeople(const SubState& subState)
{
	return std::ranges::any_of(subState.getSourceProvinceData() | std::views::keys, [](const auto& data) {
		return std::ranges::any_of(data.pops, [](const auto& pop) {
			return pop.getSize() > 0;
		});
	});
}

std::optional<std::string> V3::ClayManager::resolveRegionName(const std::string& regionName) const
{
	if (regionNames.contains(regionName))
		return regionNames.at(regionName);
	return std::nullopt;
}

bool V3::ClayManager::regionIsValid(const std::string& region) const
{
	return regionNames.contains(region);
}

bool V3::ClayManager::stateIsInRegion(const std::string& state, const std::string& region) const
{
	// "region" can be anything - state, region, geographic region, a legacy name or superregion. A state is in itself.
	const auto& canonicalName = resolveRegionName(region);
	if (!canonicalName || !regionStateNames.contains(*canonicalName))
		return false;

	return regionStateNames.at(*canonicalName).contains(state);
}

void V3::ClayManager::injectVanillaSubStates(const commonItems::ModFilesystem& vanillaFS,
	 const commonItems::ModFilesystem& dwFS,
	 const PoliticalManager& politicalManager,
	 const PopManager& popManager)
{
	Log(LogLevel::Info) << "-> Injecting Vanilla and Decentralized World substates into conversion map.";
	auto subCounter = substates.size();

	/* Land EU5 left unowned (uncolonized, wasteland, out of scope) is filled in this order:
	 * 1. Vanilla Vic3 setup for that land, with vanilla pops, when vanilla gives it to decentralized natives nobody from EU5 took over.
	 * 2. Decentralized World setup, with DW pops, when vanilla has a real nation there we can't use (there's no USA in 1337).
	 * 3. Whatever is left after both gets shoved into substates later and handed to generated decentralized countries.
	 */
	VanillaStateLoader vanillaLoader;
	vanillaLoader.loadVanillaStates(vanillaFS);
	VanillaStateLoader dwLoader;
	dwLoader.loadVanillaStates(dwFS);

	auto vanillaCounter = 0;
	auto dwCounter = 0;
	for (const auto& [stateName, state]: states)
	{
		// silently skip seas and lakes.
		if (state->isSea() || state->isLake())
			continue;

		if (!state->hasUnassignedProvinces())
			continue;
		if (vanillaLoader.getStates().contains(stateName))
			vanillaCounter += importVanillaSubStates(stateName, vanillaLoader.getStates().at(stateName), politicalManager, popManager, false);

		if (!state->hasUnassignedProvinces())
			continue;
		if (dwLoader.getStates().contains(stateName))
			dwCounter += importVanillaSubStates(stateName, dwLoader.getStates().at(stateName), politicalManager, popManager, true);
		else
			Log(LogLevel::Warning) << "Decentralized World has no state " << stateName << ", not importing substates!";
	}

	subCounter = substates.size() - subCounter;
	Log(LogLevel::Info) << "<> Imported " << subCounter << " new substates, " << vanillaCounter << " from vanilla and " << dwCounter
							  << " from Decentralized World.";
}

int V3::ClayManager::importVanillaSubStates(const std::string& stateName,
	 const VanillaStateEntry& entry,
	 const PoliticalManager& politicalManager,
	 const PopManager& popManager,
	 const bool fromDW)
{
	const auto& homeState = states.at(stateName);
	auto counter = 0;
	for (const auto& subStateEntry: entry.getSubStates())
	{
		const auto& ownerTag = subStateEntry.getOwnerTag();
		if (ownerTag.empty())
			continue;

		const auto& owner = politicalManager.getCountry(ownerTag);
		if (!isOwnerOfUse(owner, ownerTag, politicalManager, fromDW))
			continue;

		const auto availableProvinces = getAvailableProvinces(*homeState, subStateEntry.getProvinces());
		// Anything to work with?
		if (availableProvinces.empty())
			continue;

		// form new substate.
		auto newSubState = std::make_shared<SubState>();
		newSubState->setOwner(owner);
		newSubState->setProvinces(availableProvinces);
		newSubState->setSubStateTypes(subStateEntry.getSubStateTypes());
		newSubState->setHomeState(homeState);
		newSubState->setVanillaSubState();

		// How many provinces did we lose in the transfer? Ie. How many of this substate's original provinces were already assigned to some other substate?
		// We can use this ratio to cut our popcount. Or we could use any other more involved function.
		// TODO: Use any other more involved function.
		const double subStateRatio = static_cast<double>(availableProvinces.size()) / static_cast<double>(subStateEntry.getProvinces().size());
		auto newPops = prepareInjectedSubStatePops(newSubState, subStateRatio, popManager, fromDW);

		// and shove.
		newSubState->setSubStatePops(newPops);

		// and register.
		homeState->addSubState(newSubState);
		owner->addSubState(newSubState);

		substates.emplace_back(newSubState);
		++counter;
	}

	// If we imported anything, we should also copy any potential homelands. Unsure whom they belong to, but they surely won't do harm.
	// What could possibly go wrong?
	if (counter > 0)
		for (const auto& homeland: entry.getHomelands())
			homeState->addHomeland(homeland);

	return counter;
}

bool V3::ClayManager::isOwnerOfUse(const std::shared_ptr<Country>& owner,
	 const std::string& ownerTag,
	 const PoliticalManager& politicalManager,
	 const bool fromDW)
{
	// Is the owner of use? Vanilla is only of use when it's natives, as vanilla's 1836 nations have no business in an EU5 world.
	// Decentralized World is natives everywhere, but some of them sit on vanilla tags (SWE, HUN...) an EU5 country may have taken.
	if (!owner || owner->getSourceCountry())
		return false;
	if (!fromDW && !politicalManager.isTagVanillaDecentralized(ownerTag))
		return false;
	if (fromDW && !politicalManager.isTagDecentralized(ownerTag))
		return false;
	return true;
}

V3::ProvinceMap V3::ClayManager::getAvailableProvinces(const State& homeState, const std::set<std::string>& provinceIDs)
{
	// Now we have a state we can work with. Not all of its provinces are available! Some may have gone to EU5 or an earlier entry.
	const auto unassignedProvinces = homeState.getUnassignedProvinces();
	ProvinceMap availableProvinces;
	for (const auto& provinceID: provinceIDs)
		if (unassignedProvinces.contains(provinceID))
			availableProvinces.emplace(provinceID, unassignedProvinces.at(provinceID));
	return availableProvinces;
}

V3::SubStatePops V3::ClayManager::prepareInjectedSubStatePops(const std::shared_ptr<SubState>& subState,
	 double subStateRatio,
	 const PopManager& popManager,
	 const bool fromDW)
{
	// get its existing pops from wherever the substate came from.
	auto subStatePops = fromDW ? popManager.getDWSubStatePops(subState->getHomeStateName(), *subState->getOwnerTag())
										: popManager.getVanillaSubStatePops(subState->getHomeStateName(), *subState->getOwnerTag());
	if (!subStatePops)
	{
		Log(LogLevel::Warning) << "Substate for " << *subState->getOwnerTag() << " in " << subState->getHomeStateName() << " had no "
									  << (fromDW ? "DW" : "vanilla") << " pops! Leaving it to pop generation.";
		return SubStatePops();
	}

	auto importedPops = subStatePops->getPops();

	// scale the pops.
	for (auto& pop: importedPops)
	{
		const double newSize = round(static_cast<double>(pop.getSize()) * subStateRatio);
		pop.setSize(static_cast<int>(newSize));
	}
	subStatePops->setPops(importedPops);

	return *subStatePops;
}

void V3::ClayManager::shoveRemainingProvincesIntoSubStates()
{
	Log(LogLevel::Info) << "-> Shoving remaining provinces into substates.";
	auto subCounter = substates.size();

	for (const auto& [stateName, state]: states)
	{
		// do we need to do anything?
		if (!state->hasUnassignedProvinces())
			continue;

		// just sanity.
		auto unassignedProvinces = state->getUnassignedProvinces();
		if (unassignedProvinces.empty())
			continue;

		// silently skip seas and lakes.
		if (state->isSea() || state->isLake())
			continue;

		makeSubStateFromProvinces(stateName, unassignedProvinces);
	}

	subCounter = substates.size() - subCounter;
	Log(LogLevel::Info) << "<> Generated " << subCounter << " new substates.";
}

void V3::ClayManager::makeSubStateFromProvinces(const std::string& stateName, const ProvinceMap& unassignedProvinces)
{
	const auto& homeState = states.at(stateName);

	auto newSubState = std::make_shared<SubState>();
	newSubState->setProvinces(unassignedProvinces);
	newSubState->setHomeState(homeState);

	homeState->addSubState(newSubState);
	substates.emplace_back(newSubState);
}

void V3::ClayManager::squashAllSubStates(const PoliticalManager& politicalManager)
{
	Log(LogLevel::Info) << "-> Squashing substates.";
	auto subCount = substates.size();

	// replacement caches
	TagSubStates replacementTagSubStates;
	TagSubStates replacementStateSubStates;
	std::vector<std::shared_ptr<SubState>> newSubStates;

	for (const auto& [stateName, state]: states)
	{
		const auto tagSubStates = sortSubStatesByOwner(stateName, *state);

		// and squash.
		for (const auto& [tag, subStates]: tagSubStates)
		{
			if (subStates.empty())
				continue;
			auto squashedSubState = squashSubStates(subStates);

			if (!replacementTagSubStates.contains(tag))
				replacementTagSubStates.emplace(tag, std::vector<std::shared_ptr<SubState>>{});
			replacementTagSubStates.at(tag).emplace_back(squashedSubState);

			if (!replacementStateSubStates.contains(stateName))
				replacementStateSubStates.emplace(stateName, std::vector<std::shared_ptr<SubState>>{});
			replacementStateSubStates.at(stateName).emplace_back(squashedSubState);

			newSubStates.emplace_back(squashedSubState);
		}
	}

	// file to countries.
	for (const auto& [tag, country]: politicalManager.getCountries())
		if (replacementTagSubStates.contains(tag))
			country->setSubStates(replacementTagSubStates.at(tag));
		else
			country->setSubStates({});

	// file to states.
	for (const auto& [stateName, state]: states)
		if (replacementStateSubStates.contains(stateName))
			state->setSubStates(replacementStateSubStates.at(stateName));
		else
			state->setSubStates({});

	substates.swap(newSubStates);

	Log(LogLevel::Info) << "<> Substates squashed, " << substates.size() << " remain, " << subCount - substates.size() << " ditched.";
}

V3::TagSubStates V3::ClayManager::sortSubStatesByOwner(const std::string& stateName, const State& state)
{
	// sort the substates by tags.
	TagSubStates tagSubStates;
	for (const auto& subState: state.getSubStates())
	{
		if (!subState->getOwner())
		{
			// By now everyone should have an owner, decentralized countries included. One without can't be filed under a tag.
			Log(LogLevel::Warning) << "Substate in " << stateName << " has no owner at squashing time! Ditching.";
			continue;
		}
		const auto& tag = subState->getOwner()->getTag();
		if (!tagSubStates.contains(tag))
			tagSubStates.emplace(tag, std::vector<std::shared_ptr<SubState>>{});
		tagSubStates.at(tag).emplace_back(subState);
	}
	return tagSubStates;
}

std::shared_ptr<V3::SubState> V3::ClayManager::squashSubStates(const std::vector<std::shared_ptr<SubState>>& subStates)
{
	ProvinceMap provinces;
	std::set<std::string> subStateTypes;
	double weight = 0;
	std::vector<std::pair<SourceProvinceData, double>> spData;
	std::vector<Demographic> demographics;
	std::vector<EU5::Pop> sourcePops;
	SubStatePops subStatePops;
	std::vector<Pop> pops;
	int vanillaPopCount = 0;
	std::vector<std::string> vanillaBuildingElements;
	std::set<std::string> claims;

	for (const auto& subState: subStates)
	{
		provinces.insert(subState->getProvinces().begin(), subState->getProvinces().end());

		// unsure about this. If one is unincorporated, all are unincorporated?
		// TODO: See what this does
		if (!subState->getSubStateTypes().empty())
			subStateTypes = subState->getSubStateTypes();

		if (subState->getWeight())
			weight += *subState->getWeight();

		spData.insert(spData.end(), subState->getSourceProvinceData().begin(), subState->getSourceProvinceData().end());
		demographics.insert(demographics.end(), subState->getDemographics().begin(), subState->getDemographics().end());
		sourcePops.insert(sourcePops.end(), subState->getSourcePops().begin(), subState->getSourcePops().end());
		pops.insert(pops.end(), subState->getSubStatePops().getPops().begin(), subState->getSubStatePops().getPops().end());
		vanillaPopCount += subState->getVanillaPopCount();
		vanillaBuildingElements.insert(vanillaBuildingElements.end(),
			 subState->getVanillaBuildingElements().begin(),
			 subState->getVanillaBuildingElements().end());
		claims.insert(subState->getClaims().begin(), subState->getClaims().end());
	}
	auto newSubState = std::make_shared<SubState>();
	newSubState->setHomeState((*subStates.begin())->getHomeState());
	newSubState->setOwner((*subStates.begin())->getOwner());

	newSubState->setProvinces(provinces);
	newSubState->setSubStateTypes(subStateTypes);
	if (weight > 0)
		newSubState->setWeight(weight);
	newSubState->setSourceProvinceData(spData);
	newSubState->setDemographics(demographics);
	newSubState->setSourcePops(sourcePops);

	subStatePops.setTag(newSubState->getOwner()->getTag());
	subStatePops.setPops(pops);
	newSubState->setSubStatePops(subStatePops);
	newSubState->setVanillaPopCount(vanillaPopCount);
	newSubState->setVanillaBuildingElements(vanillaBuildingElements);
	newSubState->setClaims(claims);

	return newSubState;
}

std::optional<std::string> V3::ClayManager::getHistoricalCapitalState(const std::string& eu5tag) const
{
	for (const auto& substate: substates)
		if (substate->getHistoricalCapitals().contains(eu5tag))
			return substate->getHomeStateName();
	return std::nullopt;
}

std::set<std::string> V3::ClayManager::getStateNamesForRegion(const std::string& regionName) const
{
	if (const auto& canonicalName = resolveRegionName(regionName); canonicalName && regionStateNames.contains(*canonicalName))
		return regionStateNames.at(*canonicalName);

	Log(LogLevel::Warning) << "Attempting region lookup at " << regionName << " failed! It doesn't match anything we know!";
	return {};
}

std::optional<std::string> V3::ClayManager::getProvinceOwnerTag(const std::string& provinceID) const
{
	for (const auto& state: states | std::views::values)
		for (const auto& subState: state->getSubStates())
			if (subState->getProvinces().contains(provinceID))
				return subState->getOwnerTag();
	return std::nullopt;
}

std::set<std::string> V3::ClayManager::getStateProvinceIDs(const std::string& stateName) const
{
	std::set<std::string> IDs;
	if (!states.contains(stateName))
		return IDs;
	for (const auto& subState: states.at(stateName)->getSubStates())
	{
		auto subIDs = subState->getProvinceIDs();
		IDs.insert(subIDs.begin(), subIDs.end());
	}
	return IDs;
}

std::optional<std::string> V3::ClayManager::getProvinceStateName(const std::string& provinceID) const
{
	if (const auto& stateItr = provincesToStates.find(provinceID); stateItr != provincesToStates.end())
		return stateItr->second->getName();
	return std::nullopt;
}

void V3::ClayManager::filterInvalidClaims(const PoliticalManager& politicalManager) const
{
	Log(LogLevel::Info) << "-> Filtering Invalid Claims.";
	auto counter = 0;

	// dead and deleted countries get no claims.
	for (const auto& substate: substates)
	{
		std::set<std::string> validClaims;
		for (const auto& claim: substate->getClaims())
			if (politicalManager.getCountry(claim) && !politicalManager.getCountry(claim)->getSubStates().empty() &&
				 (politicalManager.getCountry(claim)->getProcessedData().type != "decentralized"))
				validClaims.emplace(claim);
			else
				++counter;
		substate->setClaims(validClaims);
	}
	Log(LogLevel::Info) << "<> Filtered " << counter << " Dead Claims.";
}

void V3::ClayManager::redistributeResourcesAndLandshares(const int splitStatePrimeLandWeight)
{
	for (const auto& state: states | std::views::values)
	{
		state->distributeLandshares(splitStatePrimeLandWeight);
		state->distributeResources();
	}
}

void V3::ClayManager::loadAdjacencies(const std::filesystem::path& filePath)
{
	coastalMapper.loadAdjacencies(filePath);
}

std::vector<std::vector<std::shared_ptr<V3::SubState>>> V3::ClayManager::getLandmasses(const std::vector<std::shared_ptr<SubState>>& subStates) const
{
	// Plain union-find over substate indices, joined whenever a province of one touches a province of another. Seas are never part
	// of a substate, so two substates across a strait stay apart - they do need a port to trade.
	std::map<std::string, size_t> provinceToSubState;
	for (size_t index = 0; index < subStates.size(); ++index)
		for (const auto& provinceID: subStates[index]->getProvinceIDs())
			provinceToSubState.emplace(provinceID, index);

	std::vector<size_t> parent(subStates.size());
	std::iota(parent.begin(), parent.end(), 0);
	auto findRoot = [&parent](size_t index) {
		while (parent[index] != index)
			index = parent[index] = parent[parent[index]];
		return index;
	};

	for (size_t index = 0; index < subStates.size(); ++index)
		for (const auto& provinceID: subStates[index]->getProvinceIDs())
			for (const auto& neighbor: coastalMapper.getAdjacencies(provinceID))
				if (const auto& match = provinceToSubState.find(neighbor); match != provinceToSubState.end())
					parent[findRoot(match->second)] = findRoot(index);

	// Landmasses keep the order of their first substate, so results are stable.
	std::vector<std::vector<std::shared_ptr<SubState>>> landmasses;
	std::map<size_t, size_t> rootToLandmass;
	for (size_t index = 0; index < subStates.size(); ++index)
	{
		const auto root = findRoot(index);
		if (!rootToLandmass.contains(root))
		{
			rootToLandmass.emplace(root, landmasses.size());
			landmasses.emplace_back();
		}
		landmasses[rootToLandmass.at(root)].push_back(subStates[index]);
	}
	return landmasses;
}

void V3::ClayManager::designatePortSites(const std::map<std::string, std::shared_ptr<Country>>& countries) const
{
	Log(LogLevel::Info) << "-> Designating port sites.";

	// A port is expensive to staff and feed, and a market only needs one where its land breaks: one port per landmass a country holds,
	// in its most populous coastal substate. The capital's landmass gets its port regardless of overseas holdings - every coastal country
	// needs one to trade - in the capital itself if that's on the coast.
	auto counter = 0;
	auto coastalCounter = 0; // what a port in every coastal substate would come to, for the log.
	for (const auto& country: countries | std::views::values)
	{
		if (!country->getSourceCountry() || country->getProcessedData().type == "decentralized")
			continue; // Decentralized nations get no buildings at all.

		for (const auto& landmass: getLandmasses(country->getSubStates()))
		{
			const auto site = pickPortSite(landmass, coastalCounter);
			if (site)
			{
				site->setPortSite();
				++counter;
			}
		}
	}

	Log(LogLevel::Info) << "<> " << counter << " port sites designated, where a port in every coastal substate would make " << coastalCounter << ".";
}

std::shared_ptr<V3::SubState> V3::ClayManager::pickPortSite(const std::vector<std::shared_ptr<SubState>>& landmass, int& coastalCounter)
{
	std::shared_ptr<SubState> site;
	for (const auto& subState: landmass)
	{
		if (!subState->isCoastal() || !subState->getVanillaBuildingElements().empty())
			continue; // vanilla imports bring their own buildings.
		++coastalCounter;
		if (subState->isCapital())
		{
			site = subState; // capital first.
			continue;
		}
		if (site && site->isCapital())
			continue;
		if (!site || subState->getSubStatePops().getPopCount() > site->getSubStatePops().getPopCount())
			site = subState; // otherwise the most populous coastal substate.
	}
	return site;
}

void V3::ClayManager::shareHarbors(const std::map<std::string, std::shared_ptr<Country>>& countries) const
{
	Log(LogLevel::Info) << "-> Sharing harbors.";

	auto shared = 0;
	auto stranded = 0;
	for (const auto& [tag, country]: countries)
	{
		std::map<std::string, std::vector<std::shared_ptr<SubState>>> holdingsByRegion;
		for (const auto& subState: country->getSubStates())
			if (const auto& region = getStrategicRegionName(subState->getHomeStateName()); region)
				holdingsByRegion[*region].emplace_back(subState);

		for (const auto& [region, holdings]: holdingsByRegion)
		{
			if (std::ranges::none_of(holdings,
					  [](const auto& subState) {
						  return holdsCoast(*subState);
					  }) ||
				 std::ranges::any_of(holdings, [this](const auto& subState) {
					 return holdsHarbor(*subState);
				 }))
				continue;
			if (takeHarborFromNeighbor(holdings))
				++shared;
			else
			{
				Log(LogLevel::Debug) << tag << " holds coast in " << region << " but no harbor, and no neighbor can spare one.";
				++stranded;
			}
		}
	}
	Log(LogLevel::Info) << "<> " << shared << " times a country took a harbor from a neighbor, " << stranded << " times there was none to take.";
}

bool V3::ClayManager::holdsHarbor(const SubState& subState) const
{
	return std::ranges::any_of(subState.getProvinces() | std::views::keys, [this](const auto& provinceID) {
		return harborLoader.getHarborProvinces().contains(provinceID);
	});
}

bool V3::ClayManager::holdsCoast(const SubState& subState)
{
	// Impassable coast doesn't count: Vic3 has no harbors there, and our blankMod keeps the coast impassable where it opened up the rest.
	return std::ranges::any_of(subState.getProvinces() | std::views::values, [](const auto& province) {
		return province->isCoastal() && !province->isImpassable();
	});
}

bool V3::ClayManager::takeHarborFromNeighbor(const std::vector<std::shared_ptr<SubState>>& holdings) const
{
	for (const auto& subState: holdings)
	{
		if (!holdsCoast(*subState) || !subState->getHomeState())
			continue;
		const auto& ourProvinces = subState->getProvinceIDs();
		for (const auto& neighbor: subState->getHomeState()->getSubStates())
		{
			if (neighbor == subState || neighbor->getOwner() == subState->getOwner() || neighbor->isTreatyPort())
				continue;
			if (takeHarborFrom(*subState, *neighbor, ourProvinces))
				return true;
		}
	}
	return false;
}

bool V3::ClayManager::takeHarborFrom(SubState& subState, SubState& neighbor, const std::set<std::string>& ourProvinces) const
{
	std::vector<std::string> harbors;
	for (const auto& provinceID: neighbor.getProvinces() | std::views::keys)
		if (harborLoader.getHarborProvinces().contains(provinceID))
			harbors.emplace_back(provinceID);
	if (harbors.size() < 2)
		return false; // They keep theirs.

	for (const auto& harbor: harbors)
	{
		// Only one that borders our land, or we'd make an exclave.
		if (std::ranges::none_of(getProvinceNeighbors(harbor), [&ourProvinces](const auto& provinceID) {
				 return ourProvinces.contains(provinceID);
			 }))
			continue;
		auto theirProvinces = neighbor.getProvinces();
		auto ourNewProvinces = subState.getProvinces();
		ourNewProvinces.emplace(harbor, theirProvinces.at(harbor));
		theirProvinces.erase(harbor);
		neighbor.setProvinces(theirProvinces);
		subState.setProvinces(ourNewProvinces);
		Log(LogLevel::Debug) << subState.getOwnerTag().value_or("nobody") << " takes harbor " << harbor << " in " << subState.getHomeStateName() << " from "
									<< neighbor.getOwnerTag().value_or("nobody") << ".";
		return true;
	}
	return false;
}

std::shared_ptr<V3::SuperRegion> V3::ClayManager::getParentSuperRegion(const std::string& regionName) const
{
	const auto& canonicalName = resolveRegionName(regionName);
	if (!canonicalName)
		return nullptr;

	if (superRegions.contains(*canonicalName))
		return superRegions.at(*canonicalName);
	if (const auto& stateSuperRegion = stateSuperRegions.find(*canonicalName); stateSuperRegion != stateSuperRegions.end())
		return stateSuperRegion->second;
	for (const auto& superRegion: superRegions | std::views::values)
		if (superRegion->containsRegion(*canonicalName))
			return superRegion;

	// States and geographic regions belong to whichever superregion holds all of their states. Geographic regions straddling
	// superregions (geographic_region_urals_old, geographic_region_old_world) have no single parent and get nothing.
	std::set<std::string> parentNames;
	for (const auto& stateName: regionStateNames.at(*canonicalName))
		for (const auto& [superRegionName, superRegion]: superRegions)
			for (const auto& region: superRegion->getRegions() | std::views::values)
				if (region->containsState(stateName))
					parentNames.emplace(superRegionName);

	if (parentNames.size() == 1)
		return superRegions.at(*parentNames.begin());
	return nullptr;
}

std::optional<std::string> V3::ClayManager::getParentRegionName(const std::string& stateName) const
{
	if (parentRegionNames.contains(stateName))
		return parentRegionNames.at(stateName);
	return std::nullopt;
}

std::optional<std::string> V3::ClayManager::getStrategicRegionName(const std::string& stateName) const
{
	if (const auto& itr = strategicRegionNames.find(stateName); itr != strategicRegionNames.end())
		return itr->second;
	return std::nullopt;
}
