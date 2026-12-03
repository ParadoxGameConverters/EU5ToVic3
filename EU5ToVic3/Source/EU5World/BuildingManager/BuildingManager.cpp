#include "BuildingManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::BuildingManager::loadBuildings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::BuildingManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& buildingID, std::istream& theStream) {
		// Demolished buildings may leave 123=none behind.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto buildingStream = std::stringstream(suspiciousItem);
		const auto newBuilding = std::make_shared<Building>(buildingStream, std::stoll(buildingID));
		if (newBuilding->getType().empty())
		{
			Log(LogLevel::Warning) << "Building " << buildingID << " has no type. Dropping it.";
			return;
		}
		buildings.emplace(newBuilding->getID(), newBuilding);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
