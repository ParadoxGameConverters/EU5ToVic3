#include "CultureTraitMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CultureTraitMapping::CultureTraitMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureTraitMapping::registerKeys()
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
	registerKeyword("tradition", [this](std::istream& theStream) {
		traditions.emplace(commonItems::getString(theStream));
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("heritage", [this](std::istream& theStream) {
		heritage = commonItems::getString(theStream);
	});
	registerKeyword("ethnicity", [this](std::istream& theStream) {
		ethnicity = commonItems::getString(theStream);
	});
	registerKeyword("obsession", [this](std::istream& theStream) {
		obsessions.emplace(commonItems::getString(theStream));
	});
	registerKeyword("graphics", [this](std::istream& theStream) {
		graphics = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
