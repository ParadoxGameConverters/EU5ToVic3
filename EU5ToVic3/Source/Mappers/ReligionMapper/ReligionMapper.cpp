#include "ReligionMapper.h"
#include "CommonRegexes.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionDefinitionLoader/ReligionDefinitionLoader.h"
#include "ReligionGroupMapper/ReligionGroupMapper.h"
#include "ReligionLoader/Religion.h"
#include "ReligionMapping.h"
#include <ranges>

namespace
{
// For religions that come with no group, or a group nobody mapped. Not really worth the trouble to put in a config file,
// as these are vanilla Vic3 names that will be around as long as the game is.
constexpr auto fallbackHeritage = "heritage_indigenous";
constexpr auto fallbackIcon = "animist";
} // namespace

void mappers::ReligionMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing religion mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << eu5ToV3ReligionMap.size() << " rules loaded.";
}

void mappers::ReligionMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const ReligionMapping theMapping(theStream);
		if (!theMapping.getV3Religion().empty() && !theMapping.getEU5Religions().empty())
			for (const auto& eu5Religion: theMapping.getEU5Religions())
				eu5ToV3ReligionMap.emplace(eu5Religion, theMapping.getV3Religion()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::ReligionMapper::getV3Religion(const std::string& eu5Religion) const
{
	if (const auto& religionItr = eu5ToV3ReligionMap.find(eu5Religion); religionItr != eu5ToV3ReligionMap.end())
		return religionItr->second;
	return std::nullopt;
}

void mappers::ReligionMapper::expandReligionMappings(const std::map<std::string, EU5::Religion>& eu5Religions)
{
	// We're looking at all eu5 religions and creating new mappings for stuff we don't recognize.
	// This means all modded and unmapped eu5 religions will be retained and map to themselves.

	const auto curSize = eu5ToV3ReligionMap.size();
	for (const auto& eu5ReligionName: eu5Religions | std::views::keys)
	{
		if (!eu5ToV3ReligionMap.contains(eu5ReligionName))
			eu5ToV3ReligionMap.emplace(eu5ReligionName, eu5ReligionName);
	}
	Log(LogLevel::Info) << "<> Additional " << eu5ToV3ReligionMap.size() - curSize << " religions imported.";
}

void mappers::ReligionMapper::generateReligionDefinitions(const commonItems::ModFilesystem& modFS,
	 const std::filesystem::path& groupMapPath,
	 const std::map<std::string, EU5::Religion>& eu5Religions,
	 const EU5::EU5LocalizationLoader& eu5Locs)
{
	Log(LogLevel::Info) << "-> Generating Religion Definitions.";

	ReligionDefinitionLoader religionDefinitionLoader;
	religionDefinitionLoader.loadDefinitions(modFS);
	ReligionGroupMapper religionGroupMapper;
	religionGroupMapper.loadMappingRules(groupMapPath);
	auto ungrouped = 0;
	std::map<std::string, std::string> unknownSources; // vic3 religion -> eu5 religion that doesn't exist

	for (const auto& [eu5ReligionName, v3ReligionName]: eu5ToV3ReligionMap)
	{
		if (vic3ReligionDefinitions.contains(v3ReligionName))
			continue;

		// do we have a ready definition already?
		if (const auto& defMatch = religionDefinitionLoader.getReligionDef(v3ReligionName))
		{
			vic3ReligionDefinitions.emplace(v3ReligionName, *defMatch);
			continue;
		}

		// A rule pointing at a Vic3 religion that doesn't exist, for an EU5 religion that doesn't exist either. Another one in the rule may.
		if (!eu5Religions.contains(eu5ReligionName))
		{
			unknownSources.emplace(v3ReligionName, eu5ReligionName);
			continue;
		}

		// generate a definition and file.
		auto newDef =
			 generateReligionDefinition(v3ReligionName, religionGroupMapper, religionDefinitionLoader, eu5Religions.at(eu5ReligionName), eu5Locs, ungrouped);
		vic3ReligionDefinitions.emplace(v3ReligionName, newDef);
	}

	for (const auto& [v3ReligionName, eu5ReligionName]: unknownSources)
		if (!vic3ReligionDefinitions.contains(v3ReligionName))
			Log(LogLevel::Warning) << "Religion " << v3ReligionName << " (from EU5 " << eu5ReligionName
										  << ") has neither a Vic3 definition nor an EU5 one to generate it from. Check religion_map.txt.";

	// Do we have excess religions in vic3 we don't reference? (atheist?)
	for (const auto& [v3ReligionName, religionDef]: religionDefinitionLoader.getReligionDefs())
	{
		if (!vic3ReligionDefinitions.contains(v3ReligionName))
			vic3ReligionDefinitions.emplace(v3ReligionName, religionDef);
	}

	Log(LogLevel::Info) << "-> Generated " << vic3ReligionDefinitions.size() << " Religion Definitions.";
	if (ungrouped > 0)
		Log(LogLevel::Warning) << ungrouped << " religions belong to EU5 religion groups that aren't in religion_group_map.txt. They got " << fallbackHeritage
									  << ".";
}

mappers::ReligionDef mappers::ReligionMapper::generateReligionDefinition(const std::string& v3ReligionName,
	 const ReligionGroupMapper& religionGroupMapper,
	 const ReligionDefinitionLoader& religionDefinitionLoader,
	 const EU5::Religion& eu5Religion,
	 const EU5::EU5LocalizationLoader& eu5Locs,
	 int& ungrouped)
{
	ReligionDef religionDef;
	religionDef.name = v3ReligionName;
	if (eu5Religion.color)
		religionDef.color = eu5Religion.color;

	// We are indiscriminately overriding vanilla vic3 locs as well, but we'll export them with a 99 prefix so base locs should apply.
	if (const auto& locs = eu5Locs.getTextInEachLanguage(eu5Religion.name))
		religionDef.locBlock = *locs;

	std::string icon;

	// can we match a group?
	if (const auto& groupMatch = religionGroupMapper.getMappingForEU5ReligionGroup(eu5Religion.group))
	{
		religionDef.heritage = groupMatch->getHeritage();
		religionDef.taboos = groupMatch->getTaboos();
		icon = groupMatch->getIcon();
	}
	else
	{
		Log(LogLevel::Debug) << "Religion " << v3ReligionName << " is using EU5 religion group \"" << eu5Religion.group << "\" which isn't mapped. Making it "
									<< fallbackHeritage << ".";
		++ungrouped;
		religionDef.heritage = fallbackHeritage;
		icon = fallbackIcon;
	}

	// Icon is a vic3 religion where we need to grab the exact icon filepath.
	if (!icon.empty())
		if (const auto& targetDef = religionDefinitionLoader.getReligionDef(icon))
			religionDef.texture = targetDef->texture;

	if (religionDef.texture.empty())
	{
		Log(LogLevel::Warning) << "Religion " << v3ReligionName << " has a misdefined icon! It gets that of " << fallbackIcon << ".";
		if (const auto& fallbackDef = religionDefinitionLoader.getReligionDef(fallbackIcon))
			religionDef.texture = fallbackDef->texture;
	}
	if (religionDef.heritage.empty())
	{
		Log(LogLevel::Warning) << "Religion " << v3ReligionName << " has no heritage, as religion_group_map.txt gives none to EU5 religion group \""
									  << eu5Religion.group << "\". Making it " << fallbackHeritage << ".";
		religionDef.heritage = fallbackHeritage;
	}

	return religionDef;
}
