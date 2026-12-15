#include "ReligionManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionLoader/ReligionLoader.h"
#include <ranges>

void EU5::ReligionManager::loadReligions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::ReligionManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	// schools, map and unique_names live here too, and we have no use for them.
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& religionID, std::istream& theStream) {
		// Deleted entries are left behind as 123=none: a lone value where the block should be. Those we skip.
		const auto newReligion = std::make_shared<SaveReligion>(theStream, std::stoi(religionID));
		if (newReligion->foundScalar())
			return;
		if (newReligion->getName().empty())
		{
			Log(LogLevel::Warning) << "Religion " << religionID << " has neither name nor definition. Dropping it.";
			return;
		}
		religions.emplace(newReligion->getID(), newReligion);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::ReligionManager::flagReligionsFromMissingMods(const ReligionLoader& religionLoader) const
{
	auto counter = 0;
	for (const auto& religion: religions | std::views::values)
		if (!religionLoader.containsReligion(religion->getName()) && !religionLoader.containsReligion(religion->getDefinition()))
		{
			religion->setFromMissingMod();
			Log(LogLevel::Debug) << "Religion " << religion->getName() << " (" << religion->getDefinition() << ") comes from a mod that is missing.";
			++counter;
		}
	if (counter > 0)
		Log(LogLevel::Warning) << counter << " religions come from mods that are missing.";
}

std::shared_ptr<EU5::SaveReligion> EU5::ReligionManager::getReligion(const int theID) const
{
	if (const auto& religionItr = religions.find(theID); religionItr != religions.end())
		return religionItr->second;
	return nullptr;
}

std::optional<std::string> EU5::ReligionManager::getReligionName(const int theID) const
{
	if (const auto& religion = getReligion(theID); religion)
		return religion->getName();
	return std::nullopt;
}
