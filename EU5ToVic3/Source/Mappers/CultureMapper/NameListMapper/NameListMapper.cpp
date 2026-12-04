#include "NameListMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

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
	if (!eu5Culture.empty())
		for (const auto& mapping: mappings)
			if (mapping.getCultures().contains(eu5Culture))
				return mapping;
	if (!eu5Dialect.empty())
		for (const auto& mapping: mappings)
			if (mapping.getDialects().contains(eu5Dialect))
				return mapping;
	if (!eu5Language.empty())
		for (const auto& mapping: mappings)
			if (mapping.getLanguages().contains(eu5Language))
				return mapping;
	for (const auto& group: eu5CultureGroups)
	{
		if (group.empty())
			continue;
		for (const auto& mapping: mappings)
			if (mapping.getCultureGroups().contains(group))
				return mapping;
	}
	return std::nullopt;
}
