#include "CultureTraitMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

void mappers::CultureTraitMapper::loadMappingRules(const std::filesystem::path& heritageFilePath,
	 const std::filesystem::path& languageFilePath,
	 const std::filesystem::path& traditionFilePath)
{
	Log(LogLevel::Info) << "-> Parsing culture trait mapping rules.";
	registerHeritageKeys();
	parseFile(heritageFilePath);
	clearRegisteredKeywords();
	registerLanguageKeys();
	parseFile(languageFilePath);
	clearRegisteredKeywords();
	registerTraditionKeys();
	parseFile(traditionFilePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << heritageMappings.size() + languageMappings.size() + traditionMappings.size() << " rules loaded.";
}

void mappers::CultureTraitMapper::loadMappingRules(std::istream& heritageStream, std::istream& languageStream, std::istream& traditionStream)
{
	registerHeritageKeys();
	parseStream(heritageStream);
	clearRegisteredKeywords();
	registerLanguageKeys();
	parseStream(languageStream);
	clearRegisteredKeywords();
	registerTraditionKeys();
	parseStream(traditionStream);
	clearRegisteredKeywords();
}

void mappers::CultureTraitMapper::registerHeritageKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		heritageMappings.emplace_back(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::CultureTraitMapper::registerLanguageKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		languageMappings.emplace_back(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::CultureTraitMapper::registerTraditionKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		traditionMappings.emplace_back(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::CultureTraitMapping> mappers::CultureTraitMapper::getTraitsForCulture(const std::string& eu5Culture,
	 const std::vector<std::string>& eu5CultureGroups,
	 const std::string& eu5Language,
	 const std::string& eu5Dialect) const
{
	// Without a heritage the culture gets no traits, so there's no point in looking for the rest.
	auto toReturn = findMapping(heritageMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect);
	if (!toReturn)
		return toReturn;

	// The heritage link has no language or traditions, those are in the other two files. If we don't find a language, it stays empty,
	// and CultureMapper::applyTraits gives the culture a default one.
	if (const auto& languageMatch = findMapping(languageMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect); languageMatch)
		toReturn->setLanguage(languageMatch->getLanguage());

	if (const auto& traditionMatch = findMapping(traditionMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect); traditionMatch)
		toReturn->setTraditions(traditionMatch->getTraditions());
	else
		toReturn->setTraditions({});

	return toReturn;
}

std::optional<mappers::CultureTraitMapping> mappers::CultureTraitMapper::findMapping(const std::vector<mappers::CultureTraitMapping>& mappings,
	 const std::string& eu5Culture,
	 const std::vector<std::string>& eu5CultureGroups,
	 const std::string& eu5Language,
	 const std::string& eu5Dialect)
{
	const auto findFirst = [&mappings](const auto& fits) -> std::optional<CultureTraitMapping> {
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
