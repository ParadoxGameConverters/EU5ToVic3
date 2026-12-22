#include "CountryMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CountryMapping::CountryMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Tag = commonItems::getString(theStream);
	});
	registerKeyword("vic3", [this](std::istream& theStream) {
		v3Tag = commonItems::getString(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
