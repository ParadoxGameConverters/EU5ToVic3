#include "UnitType.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::UnitType::UnitType(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::UnitType::registerKeys()
{
	registerKeyword("category", [this](std::istream& theStream) {
		category = commonItems::getString(theStream);
	});
	registerKeyword("copy_from", [this](std::istream& theStream) {
		copyFrom = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
