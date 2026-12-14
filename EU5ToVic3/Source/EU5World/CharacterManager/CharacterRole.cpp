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
		// When it ended doesn't matter, only that it did.
		commonItems::ignoreItem("unused", theStream);
		ended = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
