#include "WarManager.h"
#include "CommonRegexes.h"
#include "CountryManager/CountryManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void EU5::WarManager::loadWars(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::WarManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& warID, std::istream& theStream) {
		// Ended wars may linger as 123=none.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto warStream = std::stringstream(suspiciousItem);
		const auto newWar = std::make_shared<War>(warStream, std::stoll(warID));
		wars.emplace(newWar->getID(), newWar);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::WarManager::linkCountries(const CountryManager& countryManager)
{
	auto counter = 0;
	std::map<long long, std::shared_ptr<War>> survivingWars;

	for (const auto& [warID, war]: wars)
	{
		std::vector<std::string> attackers;
		std::vector<std::string> defenders;
		for (const auto& attackerID: war->getAttackerIDs())
			if (const auto& country = countryManager.getCountry(attackerID); country)
				attackers.emplace_back(country->getTag());
			else
				Log(LogLevel::Warning) << "War " << warID << " has attacker " << attackerID << " who doesn't exist. Ignoring.";
		for (const auto& defenderID: war->getDefenderIDs())
			if (const auto& country = countryManager.getCountry(defenderID); country)
				defenders.emplace_back(country->getTag());
			else
				Log(LogLevel::Warning) << "War " << warID << " has defender " << defenderID << " who doesn't exist. Ignoring.";

		if (attackers.empty() || defenders.empty())
		{
			Log(LogLevel::Warning) << "War " << warID << " (" << war->getName() << ") is missing a side. Calling it off.";
			continue;
		}
		war->setAttackers(attackers);
		war->setDefenders(defenders);
		survivingWars.emplace(warID, war);
		++counter;
	}

	wars.swap(survivingWars);
	Log(LogLevel::Info) << "<> " << counter << " wars updated.";
}
