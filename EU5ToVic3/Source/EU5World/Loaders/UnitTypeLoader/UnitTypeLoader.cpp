#include "UnitTypeLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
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
		std::string category;
		std::string copyFrom;
		parser unitParser;
		unitParser.registerKeyword("category", [&category](std::istream& stream) {
			category = commonItems::getString(stream);
		});
		unitParser.registerKeyword("copy_from", [&copyFrom](std::istream& stream) {
			copyFrom = commonItems::getString(stream);
		});
		unitParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		unitParser.parseStream(theStream);

		// Mods override a type whole. One that only copies another takes its category from there.
		copiedFrom[unitType] = copyFrom;
		if (!category.empty())
			categories[unitType] = category;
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
