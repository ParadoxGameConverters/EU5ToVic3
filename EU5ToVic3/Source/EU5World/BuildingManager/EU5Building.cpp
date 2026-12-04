#include "EU5Building.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Building::Building(std::istream& theStream, const long long theID): buildingID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Building::registerKeys()
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("level", [this](std::istream& theStream) {
		level = commonItems::getInt(theStream);
	});
	registerKeyword("location", [this](std::istream& theStream) {
		locationID = commonItems::getInt(theStream);
	});
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
