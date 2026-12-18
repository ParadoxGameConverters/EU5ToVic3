#include "CasusBelliMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CasusBelliMapping::CasusBelliMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CasusBelliMapping::registerKeys()
{
	registerKeyword("vic3", [this](std::istream& theStream) {
		diplomaticPlay = commonItems::getString(theStream);
	});
	registerKeyword("eu5", [this](std::istream& theStream) {
		casusBelli.emplace(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
