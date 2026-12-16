#include "UnitTypeLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "UnitType.h"
#include <ranges>
#include <set>

void EU5::UnitTypeLoader::loadUnitTypes(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/unit_types"))
		if (file.extension() == ".txt")
			parseFile(file);
	clearRegisteredKeywords();
	resolveCategories();
	Log(LogLevel::Info) << "<> " << copiedFrom.size() << " unit types loaded.";
}

void EU5::UnitTypeLoader::loadUnitTypes(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	resolveCategories();
}

void EU5::UnitTypeLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unitType, std::istream& theStream) {
		// Mods override a type whole. One that only copies another takes its category from there.
		const UnitType theType(theStream);
		copiedFrom[unitType] = theType.getCopyFrom();
		if (!theType.getCategory().empty())
			ownCategories[unitType] = theType.getCategory();
		else
			ownCategories.erase(unitType);
	});
}

void EU5::UnitTypeLoader::resolveCategories()
{
	// Up each copy_from chain once, now that the mods have had their say. Loops in modded chains end where they started, with nothing.
	categories.clear();
	for (const auto& unitType: copiedFrom | std::views::keys)
	{
		std::set<std::string> seen;
		auto current = unitType;
		while (!current.empty() && seen.insert(current).second)
		{
			if (const auto& itr = ownCategories.find(current); itr != ownCategories.end())
			{
				categories.emplace(unitType, itr->second);
				break;
			}
			const auto& copyItr = copiedFrom.find(current);
			if (copyItr == copiedFrom.end())
				break;
			current = copyItr->second;
		}
	}
}

std::optional<std::string> EU5::UnitTypeLoader::getCategory(const std::string& unitType) const
{
	if (const auto& itr = categories.find(unitType); itr != categories.end())
		return itr->second;
	return std::nullopt;
}
