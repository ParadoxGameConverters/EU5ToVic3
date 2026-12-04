#include "NameListMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::NameListMapping::NameListMapping(std::istream& theStream)
{
	registerkeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NameListMapping::registerkeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		cultures.emplace(commonItems::getString(theStream));
	});
	registerKeyword("eu5group", [this](std::istream& theStream) {
		cultureGroups.emplace(commonItems::getString(theStream));
	});
	registerKeyword("eu5language", [this](std::istream& theStream) {
		languages.emplace(commonItems::getString(theStream));
	});
	registerKeyword("eu5dialect", [this](std::istream& theStream) {
		dialects.emplace(commonItems::getString(theStream));
	});
	registerKeyword("name_pool", [this](std::istream& theStream) {
		namePools.emplace_back(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
