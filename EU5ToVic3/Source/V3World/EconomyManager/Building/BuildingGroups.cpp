#include "BuildingGroups.h"
#include "BuildingGroup.h"
#include "Log.h"
#include <ranges>

namespace
{
// Vanilla building group trees are 3-4 generations deep. Anything deeper is a modder's parent_group loop, and we're not climbing it forever.
constexpr int maxGenerations = 50;
} // namespace

void V3::BuildingGroups::setInfrastructureCosts()
{
	for (const auto& buildingGroup: std::views::values(buildingGroups))
	{
		auto parentGroupName = buildingGroup->getParentName();
		auto generation = 0;
		while (!buildingGroup->getInfrastructureCost() && parentGroupName && generation++ < maxGenerations)
		{
			buildingGroup->setInfrastructureCost(tryGetInfraCost(parentGroupName));
			parentGroupName = tryGetParentName(parentGroupName);
		}
	}
}

void V3::BuildingGroups::setResourceCaps()
{
	for (const auto& buildingGroup: std::views::values(buildingGroups))
	{
		auto parentGroupName = buildingGroup->getParentName();
		auto generation = 0;
		while (!buildingGroup->possibleIsResourceCapped() && parentGroupName && generation++ < maxGenerations)
		{
			buildingGroup->setResourceCap(tryGetIsCapped(parentGroupName));
			parentGroupName = tryGetParentName(parentGroupName);
		}
	}
}

void V3::BuildingGroups::addBuildingGroup(const std::shared_ptr<BuildingGroup>& theBuildingGroup)
{
	buildingGroups[theBuildingGroup->getName()] = theBuildingGroup;
}

std::optional<std::string> V3::BuildingGroups::getAncestralCategory(const std::optional<std::string>& theGroupName) const
{
	if (!theGroupName)
	{
		return std::nullopt;
	}
	auto name = theGroupName.value();
	auto generation = 0;
	while (!name.empty() && generation++ < maxGenerations)
	{
		const auto& possibleGroup = buildingGroups.find(name);
		if (possibleGroup == buildingGroups.end())
		{
			break;
		}
		const auto cat = possibleGroup->second->getCategory();
		if (cat)
		{
			return *cat;
		}
		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
		{
			break;
		}
		name = parentName.value();
	}

	return std::nullopt;
}

std::optional<std::string> V3::BuildingGroups::getAncestralGroup(const std::string& theGroupName) const
{
	auto name = theGroupName;
	auto generation = 0;
	while (!name.empty() && generation++ < maxGenerations)
	{
		const auto& possibleGroup = buildingGroups.find(name);
		if (possibleGroup == buildingGroups.end())
		{
			return std::nullopt;
		}
		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
		{
			return possibleGroup->first;
		}
		name = parentName.value();
	}

	Log(LogLevel::Warning) << "Building group " << theGroupName << " has no discernible ancestor. Is there a parent_group loop?";
	return std::nullopt;
}

bool V3::BuildingGroups::usesArableLand(const std::optional<std::string>& theGroupName) const
{
	if (!theGroupName)
	{
		return false;
	}
	auto name = theGroupName.value();
	auto generation = 0;
	while (!name.empty() && generation++ < maxGenerations)
	{
		const auto& possibleGroup = buildingGroups.find(name);
		if (possibleGroup == buildingGroups.end())
		{
			break;
		}
		if (possibleGroup->second->usesArableLand())
		{
			return true;
		}
		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
		{
			break;
		}
		name = parentName.value();
	}

	return false;
}

std::optional<std::string> V3::BuildingGroups::tryGetParentName(const std::optional<std::string>& theGroupName) const
{
	if (!theGroupName)
		return std::nullopt;

	const auto& possibleGroup = buildingGroups.find(theGroupName.value());
	if (possibleGroup != buildingGroups.end())
	{
		return possibleGroup->second->getParentName();
	}

	return std::nullopt;
}

std::optional<double> V3::BuildingGroups::tryGetInfraCost(const std::optional<std::string>& theGroupName) const
{
	if (!theGroupName)
		return std::nullopt;

	const auto& possibleGroup = buildingGroups.find(theGroupName.value());
	if (possibleGroup != buildingGroups.end())
	{
		return possibleGroup->second->getInfrastructureCost();
	}

	return std::nullopt;
}

std::optional<bool> V3::BuildingGroups::tryGetIsCapped(const std::optional<std::string>& theGroupName) const
{
	if (!theGroupName)
		return std::nullopt;

	auto possibleGroup = buildingGroups.find(theGroupName.value());
	auto generation = 0;
	while (possibleGroup != buildingGroups.end() && generation++ < maxGenerations)
	{
		// First group in the line that knows whether it's capped decides.
		if (const auto& isCapped = possibleGroup->second->possibleIsResourceCapped(); isCapped)
			return *isCapped;

		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
			break;
		possibleGroup = buildingGroups.find(*parentName); // A missing parent ends the climb, not the conversion.
	}

	return std::nullopt;
}

bool V3::BuildingGroups::isGovernmentFunded(const std::string& theGroupName) const
{
	// bg_government and bg_military say so, their children (bg_bureaucracy, bg_army...) just inherit it.
	auto possibleGroup = buildingGroups.find(theGroupName);
	auto generation = 0;
	while (possibleGroup != buildingGroups.end() && generation++ < maxGenerations)
	{
		if (const auto& funded = possibleGroup->second->possibleIsGovernmentFunded(); funded)
			return *funded;

		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
			break;
		possibleGroup = buildingGroups.find(*parentName);
	}

	return false;
}

int V3::BuildingGroups::getUrbanization(const std::string& theGroupName) const
{
	auto name = theGroupName;
	auto generation = 0;
	while (!name.empty() && generation++ < maxGenerations)
	{
		const auto& possibleGroup = buildingGroups.find(name);
		if (possibleGroup == buildingGroups.end())
		{
			break;
		}
		if (const auto& urbanization = possibleGroup->second->getUrbanization(); urbanization > 0)
		{
			return urbanization;
		}
		const auto& parentName = possibleGroup->second->getParentName();
		if (!parentName)
		{
			break;
		}
		name = parentName.value();
	}

	return 0;
}
