#include "UnitCategory.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::UnitCategory::UnitCategory(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::UnitCategory::registerKeys()
{
	registerKeyword("is_army", [this](std::istream& theStream) {
		naval = commonItems::getString(theStream) == "no";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
