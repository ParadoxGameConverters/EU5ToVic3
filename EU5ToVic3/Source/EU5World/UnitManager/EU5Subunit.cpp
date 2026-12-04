#include "EU5Subunit.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Subunit::Subunit(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Subunit::registerKeys()
{
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = commonItems::getInt(theStream);
	});
	registerKeyword("home", [this](std::istream& theStream) {
		homeID = commonItems::getInt(theStream);
	});
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("levies", [this](std::istream& theStream) {
		commonItems::ignoreItem("levies", theStream);
		levy = true;
	});
	registerKeyword("mercenary", [this](std::istream& theStream) {
		commonItems::ignoreItem("mercenary", theStream);
		mercenary = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
