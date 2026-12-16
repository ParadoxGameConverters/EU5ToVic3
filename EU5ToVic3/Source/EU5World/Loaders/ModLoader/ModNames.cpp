#include "ModNames.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "StringUtils.h"
#include <ranges>
#include <sstream>

EU5::ModNames::ModNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	// What was used before and isn't anymore. The history lists the current mods too.
	for (const auto& modName: usedMods | std::views::keys)
		droppedMods.erase(modName);
}

void EU5::ModNames::registerKeys()
{
	registerKeyword("latest_mods_used", [this](std::istream& theStream) {
		usedMods = parseModList(theStream);
	});
	registerKeyword("history_mods_used", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			for (const auto& [modName, modVersion]: parseModList(blobStream))
				droppedMods[modName].insert(modVersion);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::vector<std::pair<std::string, std::string>> EU5::ModNames::parseModList(std::istream& theStream)
{
	std::vector<std::pair<std::string, std::string>> mods;
	commonItems::parser modsParser;
	modsParser.registerRegex(commonItems::catchallRegex, [&mods](const std::string& modName, std::istream& modStream) {
		const auto version = commonItems::getString(modStream);
		mods.emplace_back(commonItems::remQuotes(modName), version);
	});
	modsParser.parseStream(theStream);
	return mods;
}
