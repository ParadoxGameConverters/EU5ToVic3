#include "ColonialTagMapping.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/SubState.h"
#include "ColonialRegionMapper/ColonialRegionMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "PoliticalManager/Country/Country.h"
#include <algorithm>

mappers::ColonialTagMapping::ColonialTagMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ColonialTagMapping::registerKeys()
{
	registerKeyword("region", [this](std::istream& theStream) {
		region = commonItems::getString(theStream);
	});
	registerKeyword("alone", [this](std::istream& theStream) {
		aloneName = commonItems::getString(theStream);
	});
	registerKeyword("tag", [this](std::istream& theStream) {
		tag = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::ColonialTagMapping::matchColonialTag(const V3::Country& country,
	 const ColonialRegionMapper& colonialRegionMapper,
	 const V3::ClayManager& clayManager) const
{
	// A tag goes to the colony whose capital is in the region; an alone name to a colony present across the whole colonial region.
	if (country.getSubStates().empty())
		return std::nullopt;
	if (!tag.empty())
		return matchByCapital(country, clayManager);
	return matchByWholeRegion(country, colonialRegionMapper, clayManager);
}

std::optional<std::string> mappers::ColonialTagMapping::matchByCapital(const V3::Country& country, const V3::ClayManager& clayManager) const
{
	// The region can be a state, or anything larger that holds states (region_gran_colombia).
	const auto& capitalStateName = country.getProcessedData().capitalStateName;
	if (capitalStateName.empty())
		return std::nullopt;
	if (capitalStateName == region || clayManager.stateIsInRegion(capitalStateName, region))
		return tag;
	return std::nullopt;
}

std::optional<std::string> mappers::ColonialTagMapping::matchByWholeRegion(const V3::Country& country,
	 const ColonialRegionMapper& colonialRegionMapper,
	 const V3::ClayManager& clayManager) const
{
	if (aloneName.empty())
	{
		Log(LogLevel::Warning) << "There is an error with " << region << " mapping in colonial_tags.txt. No alone entry.";
		return std::nullopt;
	}
	const auto& colonialRegions = colonialRegionMapper.getColonialRegions();
	if (!colonialRegions.contains(region))
	{
		Log(LogLevel::Warning) << "Attempting to colonial region match " << region << " which isn't defined in colonial_regions.txt!";
		return std::nullopt;
	}

	// what is required
	std::set<std::string> requiredStates;
	for (const auto& theRegion: colonialRegions.at(region).getRegions())
	{
		auto states = clayManager.getStateNamesForRegion(theRegion);
		requiredStates.insert(states.begin(), states.end());
	}

	// what is owned
	std::set<std::string> ownedStates;
	for (const auto& state: country.getSubStates())
		ownedStates.emplace(state->getHomeStateName());

	// do we have presence in each of the required states? No need to check for 100% ownership, presence is sufficient.
	if (std::ranges::all_of(requiredStates, [&ownedStates](const auto& requiredState) {
			 return ownedStates.contains(requiredState);
		 }))
		return aloneName;
	return std::nullopt;
}

std::optional<std::string> mappers::ColonialTagMapping::matchColonialTagByLand(const V3::Country& country, const V3::ClayManager& clayManager) const
{
	// A colony whose capital sits on the edge of things is still where most of its land is.
	if (tag.empty() || country.getSubStates().empty())
		return std::nullopt;

	const auto inRegion = std::ranges::count_if(country.getSubStates(), [this, &clayManager](const auto& subState) {
		const auto& stateName = subState->getHomeStateName();
		return stateName == region || clayManager.stateIsInRegion(stateName, region);
	});
	if (inRegion * 2 > static_cast<long long>(country.getSubStates().size()))
		return tag;
	return std::nullopt;
}
