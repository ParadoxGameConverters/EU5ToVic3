#include "ReligionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionEntry.h"
#include "ReligionManager/SaveReligion.h"
#include <ranges>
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
	// A "catholic = none" comes to us as a lone value, which we skip.
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& religionName, std::istream& theStream) {
		const ReligionEntry religionEntry(theStream, colorFactory, "Religion " + religionName);
		if (religionEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Religion " << religionName << " is not a block (" << *religionEntry.getScalar() << "). Ignoring.";
			return;
		}

		Religion religion(religionName, religionEntry.getGroup());
		religion.color = religionEntry.getColor();
		religions[religionName] = religion; // Mods override.
	});

	religionGroupsParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& groupName, std::istream& theStream) {
		// A group block is a religion block without the group, more or less.
		const ReligionEntry groupEntry(theStream, colorFactory, "Religion group " + groupName);
		if (groupEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Religion group " << groupName << " is not a block (" << *groupEntry.getScalar() << "). Ignoring.";
			return;
		}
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

void EU5::ReligionLoader::injectSaveReligions(const std::map<int, std::shared_ptr<SaveReligion>>& saveReligions)
{
	// A religion from a mod that is missing has no definition left to read, but the save still says which group it belongs to and
	// what color it wears. That is enough for the Vic3 side to generate it with a heritage picked by its group, so its believers keep
	// their faith instead of falling back to the default religion. A group from the missing mod is dropped as unknown.
	auto counter = 0;
	auto unknownGroups = 0;
	for (const auto& saveReligion: saveReligions | std::views::values)
	{
		if (!saveReligion || !saveReligion->isFromMissingMod())
			continue;

		Religion religion(saveReligion->getName(), saveReligion->getGroup());
		religion.color = saveReligion->getColor();
		if (!religion.group.empty() && !religionGroups.contains(religion.group))
		{
			Log(LogLevel::Debug) << "Save religion " << religion.name << " belongs to an unknown religion group " << religion.group << ".";
			religion.group.clear();
			++unknownGroups;
		}

		religions.emplace(religion.name, religion);
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " save religions from missing mods joined the installation's.";
	if (unknownGroups > 0)
		Log(LogLevel::Warning) << unknownGroups << " save religions from missing mods belong to religion groups we don't know.";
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
