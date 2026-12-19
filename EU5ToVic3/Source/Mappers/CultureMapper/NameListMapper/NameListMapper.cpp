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
	// From the most specific to the least, as with culture traits.
	if (const auto& match = findListing(eu5Culture, &NameListMapping::getCultures); match)
		return match;
	if (const auto& match = findListing(eu5Dialect, &NameListMapping::getDialects); match)
		return match;
	if (const auto& match = findListing(eu5Language, &NameListMapping::getLanguages); match)
		return match;
	for (const auto& group: eu5CultureGroups)
		if (const auto& match = findListing(group, &NameListMapping::getCultureGroups); match)
			return match;
	return std::nullopt;
}

std::optional<mappers::NameListMapping> mappers::NameListMapper::findListing(const std::string& key, const Listing& listing) const
{
	// The first mapping whose listing (cultures, dialects...) holds the key. An empty key matches nothing.
	if (key.empty())
		return std::nullopt;
	for (const auto& mapping: mappings)
		if ((mapping.*listing)().contains(key))
			return mapping;
	return std::nullopt;
}
