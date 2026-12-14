#include "CharacterRole.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::CharacterRole::CharacterRole(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CharacterRole::registerKeys()
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("end", [this](std::istream& theStream) {
		commonItems::ignoreItem("unused", theStream);
		over = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
