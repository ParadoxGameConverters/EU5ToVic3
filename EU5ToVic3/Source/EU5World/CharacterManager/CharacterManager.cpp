#include "CharacterManager.h"
#include "CommonRegexes.h"
#include "CultureManager/CultureManager.h"
#include "DynastyManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionManager/ReligionManager.h"
#include <ranges>

void EU5::CharacterManager::loadCharacters(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::CharacterManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& characterID, std::istream& theStream) {
		// The long dead are often reduced to 123=none.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto characterStream = std::stringstream(suspiciousItem);
		const auto newCharacter = std::make_shared<Character>(characterStream, std::stoi(characterID));
		characters.emplace(newCharacter->getID(), newCharacter);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::CharacterManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	auto brokenCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getCultureID())
			continue;
		if (const auto& cultureName = cultureManager.getCultureName(*character->getCultureID()); cultureName)
		{
			character->setCulture(*cultureName);
			++counter;
		}
		else
			++brokenCounter;
	}
	if (brokenCounter > 0)
		Log(LogLevel::Warning) << brokenCounter << " characters have cultures with no definition. They'll stay cultureless.";
	Log(LogLevel::Info) << "<> " << counter << " characters updated.";
}

void EU5::CharacterManager::linkReligions(const ReligionManager& religionManager) const
{
	auto counter = 0;
	auto brokenCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getReligionID())
			continue;
		if (const auto& religionName = religionManager.getReligionName(*character->getReligionID()); religionName)
		{
			character->setReligion(*religionName);
			++counter;
		}
		else
			++brokenCounter;
	}
	if (brokenCounter > 0)
		Log(LogLevel::Warning) << brokenCounter << " characters have religions with no definition. They'll stay godless.";
	Log(LogLevel::Info) << "<> " << counter << " characters updated.";
}

void EU5::CharacterManager::linkDynasties(const DynastyManager& dynastyManager) const
{
	auto counter = 0;
	auto brokenCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getDynastyID())
			continue; // lowborn, and that's fine.
		if (const auto& dynasty = dynastyManager.getDynasty(*character->getDynastyID()); dynasty)
		{
			character->setDynastyName(dynasty->getName());
			++counter;
		}
		else
			++brokenCounter;
	}
	if (brokenCounter > 0)
		Log(LogLevel::Warning) << brokenCounter << " characters have dynasties with no definition. They're lowborn now.";
	Log(LogLevel::Info) << "<> " << counter << " characters updated.";
}

std::shared_ptr<EU5::Character> EU5::CharacterManager::getCharacter(const int theID) const
{
	if (const auto& characterItr = characters.find(theID); characterItr != characters.end())
		return characterItr->second;
	return nullptr;
}
