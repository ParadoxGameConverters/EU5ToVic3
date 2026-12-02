#include "DynastyManager.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

void EU5::DynastyManager::loadDynasties(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::DynastyManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& dynastyID, std::istream& theStream) {
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto dynastyStream = std::stringstream(suspiciousItem);
		const auto newDynasty = std::make_shared<Dynasty>(dynastyStream, std::stoi(dynastyID));
		dynasties.emplace(newDynasty->getID(), newDynasty);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<EU5::Dynasty> EU5::DynastyManager::getDynasty(const int theID) const
{
	if (const auto& dynastyItr = dynasties.find(theID); dynastyItr != dynasties.end())
		return dynastyItr->second;
	return nullptr;
}
