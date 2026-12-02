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
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto religionStream = std::stringstream(suspiciousItem);
		const auto newReligion = std::make_shared<SaveReligion>(religionStream, std::stoi(religionID));
		if (newReligion->getName().empty())
		{
			Log(LogLevel::Warning) << "Religion " << religionID << " has neither name nor definition. Dropping it.";
			return;
		}
		religions.emplace(newReligion->getID(), newReligion);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::ReligionManager::flagDynamicReligions(const ReligionLoader& religionLoader) const
{
	auto counter = 0;
	for (const auto& religion: religions | std::views::values)
		if (!religionLoader.containsReligion(religion->getName()))
		{
			religion->setDynamic();
			++counter;
		}
	Log(LogLevel::Info) << "<> " << counter << " religions are unknown to the installation and will need generating.";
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

std::vector<std::shared_ptr<EU5::SaveReligion>> EU5::ReligionManager::getDynamicReligions() const
{
	std::vector<std::shared_ptr<SaveReligion>> dynamicReligions;
	for (const auto& religion: religions | std::views::values)
		if (religion->isDynamic())
			dynamicReligions.emplace_back(religion);
	return dynamicReligions;
}
