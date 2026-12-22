#include "PopManager.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "CultureMapper/CultureMapper.h"
#include "Loaders/PopLoader/PopLoader.h"
#include "Loaders/SuperRegionLoader/V3Region.h"
#include "Loaders/SuperRegionLoader/V3SuperRegion.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>

namespace
{
void addDemographicFixes(V3::SubState::DemographicFixes& fixes, const V3::SubState::DemographicFixes& subStateFixes)
{
	fixes.brokenSizes += subStateFixes.brokenSizes;
	fixes.invalidCultures += subStateFixes.invalidCultures;
	fixes.invalidReligions += subStateFixes.invalidReligions;
	fixes.unknownCultures += subStateFixes.unknownCultures;
	fixes.unknownReligions += subStateFixes.unknownReligions;
	fixes.unmatchedCultures += subStateFixes.unmatchedCultures;
}

// Pops are counted one by one while sterilizing, and by culture/religion pair in each substate while mapping.
void logDemographicFixes(const V3::SubState::DemographicFixes& fixes)
{
	if (fixes.brokenSizes > 0)
		Log(LogLevel::Warning) << fixes.brokenSizes << " EU5 pops have an impossible size. Dropped them.";
	if (fixes.invalidCultures > 0)
		Log(LogLevel::Warning) << fixes.invalidCultures << " EU5 pops have an invalid culture. They took their location's, their owner's or their state's.";
	if (fixes.invalidReligions > 0)
		Log(LogLevel::Warning) << fixes.invalidReligions << " EU5 pops have an invalid religion. They took their location's, their owner's or their state's.";
	if (fixes.unknownCultures > 0)
		Log(LogLevel::Warning) << fixes.unknownCultures << " groups of pops have a culture EU5 doesn't know. They took their state's vanilla culture.";
	if (fixes.unknownReligions > 0)
		Log(LogLevel::Warning) << fixes.unknownReligions << " groups of pops have a religion that maps to nothing. They took their state's vanilla religion.";
	if (fixes.unmatchedCultures > 0)
		Log(LogLevel::Warning) << fixes.unmatchedCultures << " groups of pops matched no culture. They took their state's vanilla culture.";
}

// Where did they come from? EU5 people sit in sourcePops (of EU5 substates, and in Save mode also of imported and shoved ones
// that took in EU5 people of unowned land). Everyone else came with vanilla and DW substates, or was generated for shoved land.
void logPopOrigins(const V3::ClayManager& clayManager, const Configuration::POPULATION population, const double populationMultiplier)
{
	long long eu5Pops = 0;
	long long importedPops = 0;
	long long shovedPops = 0;
	double eu5People = 0;
	for (const auto& state: clayManager.getStates() | std::views::values)
		for (const auto& subState: state->getSubStates())
		{
			if (!subState->getSourcePops().empty() && subState->getSubStatePops().getPopCount() > 0 && population == Configuration::POPULATION::Save)
			{
				eu5Pops += subState->getSubStatePops().getPopCount();
				for (const auto& pop: subState->getSourcePops())
					eu5People += pop.getSize() * V3::EU5PopSizeUnit * populationMultiplier;
			}
			else if (subState->isVanillaSubState())
				importedPops += subState->getSubStatePops().getPopCount();
			else if (!subState->getSourceProvinceData().empty())
				eu5Pops += subState->getSubStatePops().getPopCount();
			else
				shovedPops += subState->getSubStatePops().getPopCount();
		}
	Log(LogLevel::Info) << ">> " << eu5Pops << " pops live on EU5 land, " << importedPops << " came with vanilla and Decentralized World substates, "
							  << shovedPops << " were generated for shoved land.";
	if (population == Configuration::POPULATION::Save)
		Log(LogLevel::Info) << ">> EU5 people reaching Vic3 substates: " << static_cast<long long>(std::round(eu5People))
								  << ", Vic3 pops made of them: " << eu5Pops << ". The difference is rounding and pops too small to make.";
}

void logWorldDelta(const Configuration::POPULATION population, const int worldSum, const int worldTotal, const int worldDelta)
{
	if (worldTotal == 0)
		return;
	if (population == Configuration::POPULATION::Save)
		Log(LogLevel::Info) << ">> World is at " << static_cast<double>(worldSum) / static_cast<double>(worldTotal)
								  << " of vanilla population. This is EU5's doing, not ours.";
	else if (std::abs(static_cast<double>(worldDelta) / static_cast<double>(worldTotal)) > 0.001)
		Log(LogLevel::Warning) << "World delta is over one permille (" << std::abs(static_cast<double>(worldDelta) / static_cast<double>(worldTotal))
									  << "). Population got lost or made up along the way.";
	else
		Log(LogLevel::Info) << ">> World delta at " << std::abs(static_cast<double>(worldDelta) / static_cast<double>(worldTotal)) << ". Acceptable.";
}
} // namespace

void V3::PopManager::initializeVanillaPops(const commonItems::ModFilesystem& modFS, double populationMultiplier)
{
	Log(LogLevel::Info) << "-> Loading Vanilla Pops.";
	PopLoader popLoader;
	popLoader.loadPops(modFS, populationMultiplier);
	vanillaStatePops = popLoader.getStatePops();

	const auto total = std::accumulate(vanillaStatePops.begin(), vanillaStatePops.end(), 0, [](int sum, const std::pair<std::string, StatePops>& statePop) {
		return sum + statePop.second.getPopCount();
	});

	Log(LogLevel::Info) << "<> Vanilla had " << total << " pops with population multiplier: " << populationMultiplier;
}

void V3::PopManager::initializeDWPops(const commonItems::ModFilesystem& modFS, double populationMultiplier)
{
	Log(LogLevel::Info) << "-> Loading Decentralized World Pops.";
	PopLoader popLoader;
	popLoader.loadPops(modFS, populationMultiplier);
	dwStatePops = popLoader.getStatePops();

	const auto total = std::accumulate(dwStatePops.begin(), dwStatePops.end(), 0, [](int sum, const std::pair<std::string, StatePops>& statePop) {
		return sum + statePop.second.getPopCount();
	});

	Log(LogLevel::Info) << "<> Decentralized World had " << total << " pops with population multiplier: " << populationMultiplier;
}

std::optional<V3::SubStatePops> V3::PopManager::getVanillaSubStatePops(const std::string& stateName, const std::string& ownerTag) const
{
	if (!vanillaStatePops.contains(stateName))
		return std::nullopt;
	const auto& subStatePops = vanillaStatePops.at(stateName).getSubStatePops();
	for (const auto& subStatePop: subStatePops)
		if (subStatePop.getTag() == ownerTag)
			return subStatePop;
	return std::nullopt;
}

std::optional<V3::SubStatePops> V3::PopManager::getDWSubStatePops(const std::string& stateName, const std::string& ownerTag) const
{
	if (!dwStatePops.contains(stateName))
		return std::nullopt;
	const auto& subStatePops = dwStatePops.at(stateName).getSubStatePops();
	for (const auto& subStatePop: subStatePops)
		if (subStatePop.getTag() == ownerTag)
			return subStatePop;
	return std::nullopt;
}

void V3::PopManager::convertDemographics(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader) const
{
	Log(LogLevel::Info) << "-> Converting EU5 demographics.";

	// At this point, substates are formed from sane chunks, or imported from vanilla and DW, or shoved together from leftover land.
	// EU5 ones have incoming EU5 pops which we sterilize, map through culture and religion mappers, and turn into Vic3 demographics.
	// Imported and shoved ones may have taken in EU5 people of unowned land (Save population). Whatever's broken beyond repair gets
	// the state's vanilla culture and religion.

	SubState::DemographicFixes fixes;
	for (const auto& [stateName, state]: clayManager.getStates())
	{
		if (state->isSea() || state->isLake())
			continue;

		const auto defaultCulture = getDefaultCulture(stateName);
		const auto defaultReligion = getDefaultReligion(stateName);

		for (const auto& subState: state->getSubStates())
		{
			// skip imported substates that brought their own pops and took in no EU5 people.
			if (subState->isVanillaSubState() && subState->getSourceProvinceData().empty())
				continue;
			subState->convertDemographics(clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader, defaultCulture, defaultReligion);
			addDemographicFixes(fixes, subState->getDemographicFixes());
		}
	}
	logDemographicFixes(fixes);
}

std::string V3::PopManager::getDefaultCulture(const std::string& stateName) const
{
	// Last line of defense for pops with broken cultures. Unlike getDominantVanillaCulture we don't complain about unknown states,
	// as modded maps can have plenty of those and we'd be complaining for every substate.
	if (vanillaStatePops.contains(stateName))
		if (const auto best = vanillaStatePops.at(stateName).getDominantCulture(); best)
			return *best;
	return "noculture";
}

std::string V3::PopManager::getDefaultReligion(const std::string& stateName) const
{
	if (vanillaStatePops.contains(stateName))
		if (const auto best = vanillaStatePops.at(stateName).getDominantReligion(); best)
			return *best;
	return "noreligion";
}

void V3::PopManager::applyHomeLands(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Applying Homelands.";
	auto counter = 0;
	for (const auto& state: clayManager.getStates() | std::views::values)
	{
		if (state->isSea() || state->isLake())
			continue;

		for (const auto& subState: state->getSubStates())
		{
			// skip imported substates, those already have imported homelands into their states.
			if (subState->isVanillaSubState())
				continue;
			if (const auto& primaryCulture = subState->getPrimaryCulture(); primaryCulture)
			{
				state->addHomeland(*primaryCulture);
				++counter;
			}
		}
	}

	Log(LogLevel::Info) << "<> Applied " << counter << " homelands.";
}

std::string V3::PopManager::getDominantVanillaCulture(const std::string& stateName) const
{
	if (!vanillaStatePops.contains(stateName))
	{
		Log(LogLevel::Warning) << "PopManager knows nothing about vanilla state " << stateName;
		return "noculture";
	}

	const auto best = vanillaStatePops.at(stateName).getDominantCulture();
	if (!best)
	{
		Log(LogLevel::Warning) << "Vanilla state " << stateName << " is dry!";
		return "noculture";
	}

	return *best;
}

std::string V3::PopManager::getDominantVanillaReligion(const std::string& stateName) const
{
	if (!vanillaStatePops.contains(stateName))
	{
		Log(LogLevel::Warning) << "PopManager knows nothing about vanilla state " << stateName;
		return "noreligion";
	}

	const auto best = vanillaStatePops.at(stateName).getDominantReligion();
	if (!best)
	{
		Log(LogLevel::Warning) << "Vanilla state " << stateName << " is dry!";
		return "noreligion";
	}

	return *best;
}

std::string V3::PopManager::getDominantDWCulture(const std::string& stateName) const
{
	if (!dwStatePops.contains(stateName))
	{
		Log(LogLevel::Warning) << "PopManager knows nothing about DW state " << stateName;
		return "noculture";
	}

	const auto best = dwStatePops.at(stateName).getDominantCulture();
	if (!best)
	{
		Log(LogLevel::Warning) << "DW state " << stateName << " is dry!";
		return "noculture";
	}

	return *best;
}

std::string V3::PopManager::getDominantDWReligion(const std::string& stateName) const
{
	if (!dwStatePops.contains(stateName))
	{
		Log(LogLevel::Warning) << "PopManager knows nothing about DW state " << stateName;
		return "noreligion";
	}

	const auto best = dwStatePops.at(stateName).getDominantReligion();
	if (!best)
	{
		Log(LogLevel::Warning) << "DW state " << stateName << " is dry!";
		return "noreligion";
	}

	return *best;
}

void V3::PopManager::generatePops(const ClayManager& clayManager, const Configuration::POPULATION population, const double populationMultiplier)
{
	auto worldTotal = std::accumulate(vanillaStatePops.begin(), vanillaStatePops.end(), 0, [](int sum, const auto& statePops) {
		return sum + statePops.second.getPopCount();
	});
	Log(LogLevel::Info) << "-> Generating Pops. Vanilla World was: " << worldTotal << " pops, with population multipler: " << populationMultiplier;

	if (population == Configuration::POPULATION::Vanilla)
		filterVanillaMinorityStatePops(); // Save population carries its own minorities.

	/* The substate we're operating on can be any of these:
	 *
	 * 1. Normally generated from EU5, carrying its own EU5 people,
	 * 2. Imported from vanilla map, carrying its own (mostly ?) vanilla pops,
	 * 3. Shoved from unassigned provinces, carrying nothing whatsoever.
	 *
	 * 2 doesn't need work done. 3 gets Decentralized World pops in both modes, and we do them FIRST, as vanilla mode needs to know
	 * how many pops are already spoken for before distributing the rest. 1 gets either its EU5 people (Save), or a weighted share of
	 * vanilla state population colored by its EU5 people (Vanilla).
	 */

	auto absurdPops = 0;
	for (const auto& state: clayManager.getStates() | std::views::values)
	{
		if (state->isSea() || state->isLake())
			continue;

		generateShovedPops(state);

		if (population == Configuration::POPULATION::Save)
			absurdPops += generatePopsForSaveSubStates(state, populationMultiplier);
		else
			generateVanillaPops(state);
	}
	if (absurdPops > 0)
		Log(LogLevel::Warning) << absurdPops << " Vic3 pops would be larger than anyone could count. Dropped them.";

	const auto worldSum = std::accumulate(clayManager.getStates().begin(), clayManager.getStates().end(), 0, [](int sum, const auto& state) {
		return sum + state.second->getStatePopCount();
	});

	const auto worldDelta = worldSum - worldTotal;
	Log(LogLevel::Info) << "<> World now has " << worldSum << " pops (delta: " << worldDelta << " pops).";

	logPopOrigins(clayManager, population, populationMultiplier);
	logWorldDelta(population, worldSum, worldTotal, worldDelta);
}

void V3::PopManager::generateShovedPops(const std::shared_ptr<State>& state) const
{
	const auto& stateName = state->getName();
	if (!dwStatePops.contains(stateName))
		return;

	// dw pops don't have minorities.
	const auto dwStatePopCount = dwStatePops.at(stateName).getPopCount();
	const auto startingPopCount = state->getStatePopCount();

	// assigned provinces are provinces in substates that have pops inside. We need to exclude them when building ratios.
	const auto assignedProvinceCount = std::accumulate(state->getSubStates().begin(), state->getSubStates().end(), 0, [](int sum, const auto& subState) {
		if (subState->getSubStatePops().getPopCount() > 0)
			sum += static_cast<int>(subState->getProvinces().size());
		return sum;
	});

	// what is our unassigned pop count? (original statePopCount - what's in imported substates already)
	// shoved states use dw popcount and pops - we *pretend* we'll be using DW popcount for entire state
	const auto unassignedDWPopCount = std::max(dwStatePopCount - startingPopCount, 0);
	const auto unassignedProvinceCount = static_cast<int>(state->getProvinces().size()) - assignedProvinceCount;
	if (unassignedDWPopCount > 0 && unassignedProvinceCount > 0)
		generatePopsForShovedSubStates(state, unassignedDWPopCount, unassignedProvinceCount);
}

void V3::PopManager::generateVanillaPops(const std::shared_ptr<State>& state) const
{
	const auto& stateName = state->getName();
	if (!vanillaStatePops.contains(stateName))
	{
		Log(LogLevel::Warning) << "State " << stateName << " is unknown to vanilla. Not creating pops.";
		return;
	}
	if (state->getProvinces().empty())
		return;

	auto minorityPopCount = 0;
	if (vanillaMinorityStatePops.contains(stateName))
		minorityPopCount = vanillaMinorityStatePops.at(stateName).getPopCount();

	// do not count minorities towards vanilla population as they get added separately.
	const auto vanillaStatePopCount = vanillaStatePops.at(stateName).getPopCount() - minorityPopCount;
	// we're assuming minorities are never slaves.
	const auto vanillaStateSlavePopCount = vanillaStatePops.at(stateName).getSlavePopCount();

	// normal/imported states use vanilla popcount and pops (with minorities) - we *pretend* we've been using vanilla popcount from the start.
	// cap the popcap at whatever clay isn't already assigned.
	const auto assignedProvinceCount = std::accumulate(state->getSubStates().begin(), state->getSubStates().end(), 0, [](int sum, const auto& subState) {
		if (subState->getSubStatePops().getPopCount() > 0)
			sum += static_cast<int>(subState->getProvinces().size());
		return sum;
	});

	const double unassignedClayRatio =
		 static_cast<double>(state->getProvinces().size() - assignedProvinceCount) / static_cast<double>(state->getProvinces().size());
	const auto unassignedVanillaPopCount = std::max(static_cast<int>(std::round(vanillaStatePopCount * unassignedClayRatio)), 0);
	const auto unassignedVanillaSlavePopCount = std::max(static_cast<int>(std::round(vanillaStateSlavePopCount * unassignedClayRatio)), 0);
	if (unassignedVanillaPopCount > 0)
		generatePopsForNormalSubStates(state, unassignedVanillaPopCount, unassignedVanillaSlavePopCount);
}

int V3::PopManager::generatePopsForSaveSubStates(const std::shared_ptr<State>& state, const double populationMultiplier) const
{
	const auto& stateName = state->getName();
	auto dropped = 0;

	for (const auto& subState: state->getSubStates())
	{
		if (subState->getSubStatePops().getPopCount() > 0)
			continue; // imported or shoved, already populated.

		if (!subState->getSourcePops().empty())
			dropped += subState->generatePopsFromSource(populationMultiplier);

		// We know what vanilla would have here. Economy wants to know this.
		if (vanillaStatePops.contains(stateName))
			subState->setVanillaPopCount(generatePopCountForNormalSubState(subState, vanillaStatePops.at(stateName).getPopCount()));

		if (subState->getSubStatePops().getPopCount() > 0)
			continue;

		// EU5's people here came to nobody (a few souls split between provinces), so those it came with from vanilla or DW stay.
		if (subState->restoreImportedPops())
			continue;

		// An owned substate without people. EU5 location was empty (or all of its pops were garbage). An empty state is a dead state,
		// so we hand it its province share of vanilla population, in vanilla's colors.
		if (!vanillaStatePops.contains(stateName) || state->getProvinces().empty())
			continue;
		const auto provinceShare = static_cast<double>(subState->getProvinces().size()) / static_cast<double>(state->getProvinces().size());
		const auto popCount = static_cast<int>(std::round(vanillaStatePops.at(stateName).getPopCount() * provinceShare));
		if (popCount <= 0)
			continue;
		Log(LogLevel::Warning) << "Substate " << subState->getOwnerTag().value_or("(unowned)") << " in " << stateName << " has no EU5 people! Substituting "
									  << popCount << " vanilla ones.";
		subState->addPop(Pop(getDefaultCulture(stateName), getDefaultReligion(stateName), "", popCount));
	}
	return dropped;
}

void V3::PopManager::filterVanillaMinorityStatePops()
{
	Log(LogLevel::Info) << "-> Filtering Vanilla Minority Pops.";
	auto counter = 0;

	for (auto& [stateName, statePops]: vanillaStatePops)
	{
		vanillaMinorityStatePops.emplace(stateName, StatePops());
		for (auto& subStatePops: statePops.getSubStatePops())
		{
			SubStatePops newSubStatePops;
			newSubStatePops.setTag(subStatePops.getTag());
			for (auto& pop: subStatePops.getPops())
			{
				auto newPop = pop;
				if (minorityPopMapper.blankMajorityFromMinority(newPop))
				{
					newSubStatePops.addPop(newPop);
					++counter;
				}
			}
			vanillaMinorityStatePops.at(stateName).addSubStatePops(newSubStatePops);
		}
	}
	Log(LogLevel::Info) << "<> Fished out " << counter << " minority pops.";
}

void V3::PopManager::generatePopsForNormalSubStates(const std::shared_ptr<State>& state, const int unassignedPopCount, const int unassignedSlavePopCount) const
{
	const auto& stateName = state->getName();

	for (const auto& subState: state->getSubStates())
	{
		if (subState->getSubStatePops().getPopCount() > 0)
			continue;

		if (!subState->getWeight())
		{
			std::string warnString = "Substate ";
			if (subState->getOwnerTag())
			{
				warnString += *subState->getOwnerTag();
			}
			else
			{
				warnString += "(shoved)";
			}
			warnString += " in " + stateName + " (provinces";
			for (const auto& pid: subState->getProvinceIDs())
			{
				warnString += " " + pid;
			}
			warnString += ") has NO WEIGHT! It's supposed to be imported from EU5! Not generating pops!";
			Log(LogLevel::Warning) << warnString;
			continue;
		}

		const auto generatedPopCount = generatePopCountForNormalSubState(subState, unassignedPopCount);
		const auto generatedSlavePopCount = generatePopCountForNormalSubState(subState, unassignedSlavePopCount);
		const auto vanillaPopCount = generatePopCountForNormalSubState(subState, vanillaStatePops.at(stateName).getPopCount());
		subState->generatePops(generatedPopCount, generatedSlavePopCount);
		subState->setStageForMinorities(true);
		subState->setVanillaPopCount(vanillaPopCount);
	}

	if (!vanillaMinorityStatePops.contains(stateName) || vanillaMinorityStatePops.at(stateName).getPopCount() == 0)
	{
		for (const auto& subState: state->getSubStates())
			subState->setStageForMinorities(false);
		return;
	}

	for (const auto& subState: state->getSubStates())
	{
		if (!subState->isStagedForMinorities())
			continue;
		const auto generatedPopCount = generatePopCountForNormalSubState(subState, unassignedPopCount);
		// if we assigned 10k out of 80k unassigned pops to this substate, then multiply vanilla minority popcount by 1/8, and get that many pops.
		const double minorityPopSizeTotal = std::round(static_cast<double>(vanillaMinorityStatePops.at(stateName).getPopCount()) *
																	  static_cast<double>(generatedPopCount) / static_cast<double>(unassignedPopCount));
		auto minorityPops = generateMinorityPops(stateName,
			 minorityPopSizeTotal,
			 subState->getSubStatePops().getDominantCulture(),
			 subState->getSubStatePops().getDominantReligion());
		subState->addPops(minorityPops);
		subState->setStageForMinorities(false);
	}
}

void V3::PopManager::generatePopsForShovedSubStates(const std::shared_ptr<State>& state, int unassignedPopCount, int unassignedProvinceCount) const
{
	const auto& stateName = state->getName();
	for (const auto& subState: state->getSubStates())
	{
		if (subState->getSubStatePops().getPopCount() > 0)
			continue;

		// Shoved substates have no demographics at all. Neither do EU5 substates made of empty locations, and those get the same treatment.
		if (subState->getDemographics().empty())
		{
			const auto generatedPopCount = generatePopCountForShovedSubState(subState, unassignedPopCount, unassignedProvinceCount);
			// We have no demographics! Use best guess. Also default religion to culture default.
			auto pop = Pop(getDominantDWCulture(stateName), "", "", generatedPopCount);
			subState->addPop(pop);
			// and we're done with this one.
		}
	}
}

std::vector<V3::Pop> V3::PopManager::generateMinorityPops(const std::string& stateName,
	 double neededPopSizeTotal,
	 const std::optional<std::string>& dominantCulture,
	 const std::optional<std::string>& dominantReligion) const
{
	std::vector<Pop> toReturn;
	if (!vanillaMinorityStatePops.contains(stateName) || vanillaMinorityStatePops.at(stateName).getPopCount() == 0)
		return toReturn;

	const auto vanillaPopSizeTotal = static_cast<double>(vanillaMinorityStatePops.at(stateName).getPopCount());
	for (const auto& subStatePops: vanillaMinorityStatePops.at(stateName).getSubStatePops())
	{
		for (const auto& pop: subStatePops.getPops())
		{
			auto newPop = pop;
			const double ratio = neededPopSizeTotal / vanillaPopSizeTotal;
			const double newSize = std::round(ratio * pop.getSize());
			newPop.setSize(static_cast<int>(newSize));
			if (newPop.getCulture().empty())
			{
				if (dominantCulture)
					newPop.setCulture(*dominantCulture);
				else
					continue;
			}
			if (newPop.getReligion().empty())
			{
				if (dominantReligion)
					newPop.setReligion(*dominantReligion);
				else
					continue;
			}
			toReturn.emplace_back(newPop);
		}
	}
	return toReturn;
}

int V3::PopManager::generatePopCountForNormalSubState(const std::shared_ptr<SubState>& subState, int unassignedPopCount)
{
	const auto& state = subState->getHomeState();
	const auto totalWeight = state->getTotalSubStateWeight();
	if (!subState->getWeight() || totalWeight <= 0)
		return 0; // Weightless substates in weightless states get nothing.

	const double subStateWeightRatio = *subState->getWeight() / totalWeight;

	// Size doesn't matter, only weight does. If our weight is 100 (from combined population etc), and entire state had 1000 weight, we get 10% pops
	// regardles of how big the substate is.

	return static_cast<int>(round(subStateWeightRatio * static_cast<double>(unassignedPopCount)));
}

int V3::PopManager::generatePopCountForShovedSubState(const std::shared_ptr<SubState>& subState, int unassignedPopCount, int unassignedProvinces)
{
	// TODO: Use a better method. Any method is better than this:

	const double subStateRatio = static_cast<double>(subState->getProvinces().size()) / static_cast<double>(unassignedProvinces);
	return static_cast<int>(round(subStateRatio * static_cast<double>(unassignedPopCount)));
}

void V3::PopManager::loadMinorityPopRules(const std::filesystem::path& filePath)
{
	minorityPopMapper.loadMappingRules(filePath);
}

void V3::PopManager::injectReligionsIntoVanillaPops(const std::map<std::string, mappers::CultureDef>& cultureDefs)
{
	Log(LogLevel::Info) << "-> Injecting Religion into Vanilla Pops.";
	vanillaStatePops = injectReligionsIntoPops(cultureDefs, vanillaStatePops);
	Log(LogLevel::Info) << "<> Updated vanilla pops.";
}

void V3::PopManager::injectReligionsIntoDWPops(const std::map<std::string, mappers::CultureDef>& cultureDefs)
{
	Log(LogLevel::Info) << "-> Injecting Religion into Decentralized World Pops.";
	dwStatePops = injectReligionsIntoPops(cultureDefs, dwStatePops);
	Log(LogLevel::Info) << "<> Updated decentralized world pops.";
}

std::map<std::string, V3::StatePops> V3::PopManager::injectReligionsIntoPops(const std::map<std::string, mappers::CultureDef>& cultureDefs,
	 const std::map<std::string, StatePops>& pops)
{
	std::map<std::string, StatePops> newVanillaPops;
	for (const auto& [stateName, statePops]: pops)
	{
		StatePops newStatePops;
		newStatePops.setStateName(stateName);
		for (const auto& subStatePops: statePops.getSubStatePops())
		{
			SubStatePops newSubStatePops;
			newSubStatePops.setTag(subStatePops.getTag());
			for (const auto& pop: subStatePops.getPops())
			{
				auto newPop = pop;
				if (pop.getReligion().empty() && cultureDefs.contains(pop.getCulture()) && cultureDefs.at(pop.getCulture()).religion)
					newPop.setReligion(*cultureDefs.at(pop.getCulture()).religion);

				newSubStatePops.addPop(newPop);
			}
			newStatePops.addSubStatePops(newSubStatePops);
		}
		newVanillaPops.emplace(stateName, newStatePops);
	}
	return newVanillaPops;
}

void V3::PopManager::liberateSlaves(const PoliticalManager& politicalManager)
{
	Log(LogLevel::Info) << "-> Liberating slaves where it is banned.";
	auto counter = 0;

	for (const auto& country: politicalManager.getCountries() | std::views::values)
	{
		if (!country->hasLaw("law_slavery_banned"))
			continue;
		for (const auto& subState: country->getSubStates())
		{
			if (subState->getSubStatePops().getSlavePopCount() == 0)
				continue;
			auto newSubStatePops = subState->getSubStatePops();
			std::vector<Pop> newPops;
			for (const auto& pop: subState->getSubStatePops().getPops())
			{
				if (pop.getType() == "slaves")
				{
					Pop newPop = pop;
					newPop.setType("");
					newPops.emplace_back(newPop);
					++counter;
				}
				else
				{
					newPops.emplace_back(pop);
				}
			}
			newSubStatePops.setPops(newPops);
			subState->setSubStatePops(newSubStatePops);
		}
	}
	Log(LogLevel::Info) << "<> Liberated " << counter << " Slave Pops.";
}
