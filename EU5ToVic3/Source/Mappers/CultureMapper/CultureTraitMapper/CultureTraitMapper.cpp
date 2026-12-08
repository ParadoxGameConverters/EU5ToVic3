#include "CultureTraitMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

std::optional<mappers::CultureTraitMapping> mappers::CultureTraitMapper::findMapping(const std::vector<mappers::CultureTraitMapping>& mappings,
	 const std::string& eu5Culture,
	 const std::vector<std::string>& eu5CultureGroups,
	 const std::string& eu5Language,
	 const std::string& eu5Dialect)
{
	// From the most specific to the least. A culture beats its dialect, a dialect beats its language, and the language beats
	// whatever groups the culture is in. Groups go in the order the culture lists them, which is most unique first.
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
		heritageMappings.emplace_back(CultureTraitMapping(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::CultureTraitMapper::registerLanguageKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		languageMappings.emplace_back(CultureTraitMapping(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::CultureTraitMapper::registerTraditionKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		traditionMappings.emplace_back(CultureTraitMapping(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::CultureTraitMapping> mappers::CultureTraitMapper::getTraitsForCulture(const std::string& eu5Culture,
	 const std::vector<std::string>& eu5CultureGroups,
	 const std::string& eu5Language,
	 const std::string& eu5Dialect) const
{
	// Heritage first. No heritage, no deal.
	auto toReturn = findMapping(heritageMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect);
	if (!toReturn)
		return std::nullopt;

	// We found something, let's fill up the language and traditions (if any).
	if (const auto& languageMatch = findMapping(languageMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect); languageMatch)
	{
		toReturn->setLanguage(languageMatch->getLanguage());
	}
	else
	{
		Log(LogLevel::Warning) << "EU5 culture " << eu5Culture << " (language: " << eu5Language
									  << ") has no language mapped in culture_trait_language_map.txt! This is severely bad. Fix this asap! Assigning ... GREEK.";
		toReturn->setLanguage("language_greek");
	}

	if (const auto& traditionMatch = findMapping(traditionMappings, eu5Culture, eu5CultureGroups, eu5Language, eu5Dialect); traditionMatch)
		toReturn->setTraditions(traditionMatch->getTraditions());
	else
		toReturn->setTraditions({});

	return toReturn;
}
