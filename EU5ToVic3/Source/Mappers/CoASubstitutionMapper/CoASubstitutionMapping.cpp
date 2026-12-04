#include "CoASubstitutionMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CoASubstitutionMapping::CoASubstitutionMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CoASubstitutionMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Textures.emplace(commonItems::getString(theStream));
	});
	registerKeyword("vic3", [this](std::istream& theStream) {
		vic3Texture = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
