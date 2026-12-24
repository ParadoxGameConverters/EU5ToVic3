#include "NameListMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

void mappers::NameListMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing name list mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::NameListMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NameListMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const NameListMapping theMapping(theStream);
		if (!theMapping.getNamePools().empty())
			mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::NameListMapping> mappers::NameListMapper::getNamesForCulture(const std::string& eu5Culture,
	 const std::vector<std::string>& eu5CultureGroups,
	 const std::string& eu5Language,
	 const std::string& eu5Dialect) const
{
	const auto findFirst = [this](const auto& fits) -> std::optional<NameListMapping> {
		if (const auto& mappingItr = std::ranges::find_if(mappings, fits); mappingItr != mappings.end())
			return *mappingItr;
		return std::nullopt;
	};

	// Look for the culture by name, then by its dialect, then by its language, and finally by its culture groups, in the order the
	// culture lists them. The first link found is the one we use.
	if (const auto& match = findFirst([&eu5Culture](const auto& mapping) {
			 return mapping.getCultures().contains(eu5Culture);
		 });
		 match)
		return match;
	if (const auto& match = findFirst([&eu5Dialect](const auto& mapping) {
			 return mapping.getDialects().contains(eu5Dialect);
		 });
		 match)
		return match;
	if (const auto& match = findFirst([&eu5Language](const auto& mapping) {
			 return mapping.getLanguages().contains(eu5Language);
		 });
		 match)
		return match;
	for (const auto& group: eu5CultureGroups)
		if (const auto& match = findFirst([&group](const auto& mapping) {
				 return mapping.getCultureGroups().contains(group);
			 });
			 match)
			return match;
	return std::nullopt;
}
