#include "SubunitManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::SubunitManager::loadSubunits(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::SubunitManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& subunitID, std::istream& theStream) {
		// Disbanded and sunk ones may leave 123=none behind.
		const auto newSubunit = std::make_shared<Subunit>(theStream);
		if (newSubunit->foundScalar())
			return;
		if (newSubunit->getType().empty() || !newSubunit->getOwnerID())
		{
			Log(LogLevel::Warning) << "Subunit " << subunitID << " has no type or owner. Dropping it.";
			return;
		}
		subunits.emplace(std::stoll(subunitID), newSubunit);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
