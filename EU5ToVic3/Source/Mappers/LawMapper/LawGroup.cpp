#include "LawGroup.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::LawGroup::LawGroup(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LawGroup::registerKeys()
{
	registerKeyword("coastal_only", [this](std::istream& theStream) {
		coastalOnly = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("social_hierarchy", [this](std::istream& theStream) {
		socialHierarchy = commonItems::getString(theStream);
	});
	registerKeyword("literate_fallback", [this](std::istream& theStream) {
		literateFallback = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& lawName, std::istream& theStream) {
		laws.emplace(lawName, LawMapping(theStream));
	});
}
