#include "UnitTypeLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "UnitType.h"
#include <set>

void EU5::UnitTypeLoader::loadUnitTypes(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/unit_types"))
		if (file.extension() == ".txt")
			parseFile(file);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << copiedFrom.size() << " unit types loaded.";
}

void EU5::UnitTypeLoader::loadUnitTypes(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::UnitTypeLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unitType, std::istream& theStream) {
		// Mods override a type whole. One that only copies another takes its category from there.
		const UnitType theType(theStream);
		copiedFrom[unitType] = theType.getCopyFrom();
		if (!theType.getCategory().empty())
			categories[unitType] = theType.getCategory();
		else
			categories.erase(unitType);
	});
}

std::optional<std::string> EU5::UnitTypeLoader::getCategory(const std::string& unitType) const
{
	// Up the copy_from chain until someone says. Loops in modded chains end where they started.
	std::set<std::string> seen;
	auto current = unitType;
	while (!current.empty() && !seen.contains(current))
	{
		if (const auto& itr = categories.find(current); itr != categories.end())
			return itr->second;
		seen.emplace(current);
		const auto& copyItr = copiedFrom.find(current);
		if (copyItr == copiedFrom.end())
			break;
		current = copyItr->second;
	}
	return std::nullopt;
}
