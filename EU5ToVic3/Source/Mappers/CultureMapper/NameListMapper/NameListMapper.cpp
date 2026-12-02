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
		mappings.emplace_back(NameListMapping(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::NameListMapping> mappers::NameListMapper::getNamesForCulture(const std::string& eu5Culture, const std::string& eu5CultureGroup) const
{
	for (const auto& mapping: mappings)
		if (!eu5Culture.empty() && mapping.getCulture() == eu5Culture || !eu5CultureGroup.empty() && mapping.getCultureGroup() == eu5CultureGroup)
			return mapping;
	return std::nullopt;
}
