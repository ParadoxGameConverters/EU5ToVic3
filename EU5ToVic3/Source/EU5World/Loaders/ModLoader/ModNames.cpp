#include "ModNames.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "StringUtils.h"

EU5::ModNames::ModNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	modsParser.clearRegisteredKeywords();
}

void EU5::ModNames::registerKeys()
{
	registerKeyword("latest_mods_used", [this](std::istream& theStream) {
		modsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	modsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& modName, std::istream& theStream) {
		const auto version = commonItems::getString(theStream);
		usedMods.emplace_back(commonItems::remQuotes(modName), version);
	});
}
