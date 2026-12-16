#include "LocationTemplate.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::LocationTemplate::LocationTemplate(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::LocationTemplate::registerKeys()
{
	registerKeyword("culture", [this](std::istream& theStream) {
		culture = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
