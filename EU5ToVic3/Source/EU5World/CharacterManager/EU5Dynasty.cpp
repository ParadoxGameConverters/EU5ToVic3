#include "EU5Dynasty.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Dynasty::Dynasty(std::istream& theStream, const int theID): dynastyID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	if (name.empty())
		name = key;
}

void EU5::Dynasty::registerKeys()
{
	registerKeyword("key", [this](std::istream& theStream) {
		key = commonItems::getString(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
