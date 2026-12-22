#include "WesternizationMapper.h"
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "WesternizationMapping.h"
#include <algorithm>

void mappers::WesternizationMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing westernization groups.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Parsed " << westernizations.size() << " groups.";
}

void mappers::WesternizationMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::WesternizationMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const WesternizationMapping mapping(theStream);
		for (const auto& trait: mapping.getTraits())
		{
			westernizations.emplace(trait, mapping.getWesternization());
			literacies.emplace(trait, mapping.getLiteracy());
			industries.emplace(trait, mapping.getIndustry());
		}
	});
}

int mappers::WesternizationMapper::getWesternizationForCulture(const CultureDef& culture) const
{
	return getHighestLevel(westernizations, culture);
}

int mappers::WesternizationMapper::getIndustryForCulture(const CultureDef& culture) const
{
	return getHighestLevel(industries, culture);
}

int mappers::WesternizationMapper::getLiteracyForCulture(const CultureDef& culture) const
{
	return getHighestLevel(literacies, culture);
}

bool mappers::WesternizationMapper::isLinked(const CultureDef& culture) const
{
	// Every link fills all three tables, so one of them tells.
	return std::ranges::any_of(getTraits(culture), [this](const std::string& trait) {
		return westernizations.contains(trait);
	});
}

int mappers::WesternizationMapper::getHighestLevel(const std::map<std::string, int>& levels, const CultureDef& culture)
{
	auto maxLevel = 0;
	for (const auto& trait: getTraits(culture))
		if (const auto& level = levels.find(trait); level != levels.end())
			maxLevel = std::max(maxLevel, level->second);
	return maxLevel;
}

std::set<std::string> mappers::WesternizationMapper::getTraits(const CultureDef& culture)
{
	auto traits = culture.traditions;
	if (culture.language)
		traits.emplace(*culture.language);
	if (culture.heritage)
		traits.emplace(*culture.heritage);
	return traits;
}
