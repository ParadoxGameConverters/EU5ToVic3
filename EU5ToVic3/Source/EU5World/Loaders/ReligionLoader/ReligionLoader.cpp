#include "ReligionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionEntry.h"
#include <sstream>

void EU5::ReligionLoader::loadReligions(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);

	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/religion_groups"))
		if (file.extension() == ".txt")
			religionGroupsParser.parseFile(file);
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/religions"))
		if (file.extension() == ".txt")
			parseFile(file);

	clearRegisteredKeywords();
	religionGroupsParser.clearRegisteredKeywords();

	verifyReligions();

	Log(LogLevel::Info) << "<> " << religions.size() << " religions in " << religionGroups.size() << " religion groups loaded.";
}

void EU5::ReligionLoader::loadReligions(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	religionGroupsParser.clearRegisteredKeywords();
}

void EU5::ReligionLoader::loadReligionGroups(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	religionGroupsParser.parseStream(theStream);
	clearRegisteredKeywords();
	religionGroupsParser.clearRegisteredKeywords();
}

void EU5::ReligionLoader::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	// Look before we leap, a "catholic = none" would otherwise swallow whatever comes after it.
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& religionName, std::istream& theStream) {
		const auto religionBlob = commonItems::stringOfItem(theStream).getString();
		if (religionBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Religion " << religionName << " is not a block (" << religionBlob << "). Ignoring.";
			return;
		}
		std::stringstream religionStream(religionBlob);
		const ReligionEntry religionEntry(religionStream, colorFactory);

		Religion religion(religionName, religionEntry.getGroup());
		religion.color = religionEntry.getColor();
		religion.tags = religionEntry.getTags();
		religion.language = religionEntry.getLanguage();
		religions[religionName] = religion; // Mods override.
	});

	religionGroupsParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& groupName, std::istream& theStream) {
		const auto groupBlob = commonItems::stringOfItem(theStream).getString();
		if (groupBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Religion group " << groupName << " is not a block (" << groupBlob << "). Ignoring.";
			return;
		}
		// A group block is a religion block without the group, more or less.
		std::stringstream groupStream(groupBlob);
		const ReligionEntry groupEntry(groupStream, colorFactory);
		religionGroups[groupName] = ReligionGroup{groupName, groupEntry.getColor()};
	});
}

void EU5::ReligionLoader::verifyReligions()
{
	// We keep religions that point to nothing. Pops can still have them and mappers can still map them by name.
	for (auto& [religionName, religion]: religions)
	{
		if (religion.group.empty())
		{
			Log(LogLevel::Warning) << "Religion " << religionName << " has no religion group.";
		}
		else if (!religionGroups.contains(religion.group))
		{
			Log(LogLevel::Warning) << "Religion " << religionName << " belongs to an unknown religion group " << religion.group << ". Dropping the group.";
			religion.group.clear();
		}

		if (!religion.color)
		{
			if (!religion.group.empty() && religionGroups.at(religion.group).color)
			{
				Log(LogLevel::Warning) << "Religion " << religionName << " has no color. Borrowing one from " << religion.group << ".";
				religion.color = religionGroups.at(religion.group).color;
			}
			else
			{
				Log(LogLevel::Warning) << "Religion " << religionName << " has no color, and neither does its group. Vic3 side will have to improvise.";
			}
		}
	}
}

std::optional<EU5::Religion> EU5::ReligionLoader::getReligion(const std::string& religion) const
{
	if (const auto& religionItr = religions.find(religion); religionItr != religions.end())
		return religionItr->second;
	return std::nullopt;
}

std::optional<std::string> EU5::ReligionLoader::getGroupForReligion(const std::string& religion) const
{
	const auto& religionItr = religions.find(religion);
	if (religionItr == religions.end() || religionItr->second.group.empty())
		return std::nullopt;

	return religionItr->second.group;
}

std::set<std::string> EU5::ReligionLoader::getReligionsInGroup(const std::string& religionGroup) const
{
	std::set<std::string> toReturn;
	for (const auto& [religionName, religion]: religions)
		if (religion.group == religionGroup)
			toReturn.emplace(religionName);
	return toReturn;
}
