#include "CultureLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>
#include <sstream>

void EU5::CultureLoader::loadCultures(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);

	// Order matters only for verification, which comes at the end, but it's nice to go from the bottom up.
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/language_families"))
		if (file.extension() == ".txt")
			languageFamiliesParser.parseFile(file);
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/languages"))
		if (file.extension() == ".txt")
			languagesParser.parseFile(file);
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/culture_groups"))
		if (file.extension() == ".txt")
			cultureGroupsParser.parseFile(file);
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/cultures"))
		if (file.extension() == ".txt")
			parseFile(file);

	clearAllRegisteredKeywords();

	verifyCultures();

	Log(LogLevel::Info) << "<> " << cultures.size() << " cultures, " << cultureGroupNames.size() << " culture groups, " << languages.size() << " languages, "
							  << dialectLanguages.size() << " dialects and " << languageFamilies.size() << " language families loaded.";
}

void EU5::CultureLoader::loadCultures(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearAllRegisteredKeywords();
}

void EU5::CultureLoader::loadCultureGroups(std::istream& theStream)
{
	const commonItems::Color::Factory noColors; // Groups have no colors worth having.
	registerKeys(noColors);
	cultureGroupsParser.parseStream(theStream);
	clearAllRegisteredKeywords();
}

void EU5::CultureLoader::loadLanguages(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	languagesParser.parseStream(theStream);
	clearAllRegisteredKeywords();
}

void EU5::CultureLoader::loadLanguageFamilies(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	languageFamiliesParser.parseStream(theStream);
	clearAllRegisteredKeywords();
}

void EU5::CultureLoader::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	// Every entry in every one of these files is supposed to be a block. Modded files are not always what they're supposed to be,
	// and a "culture = none" would have a parser eat the next culture whole, so we look before we leap.
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& cultureName, std::istream& theStream) {
		const auto cultureBlob = commonItems::stringOfItem(theStream).getString();
		if (cultureBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Culture " << cultureName << " is not a block (" << cultureBlob << "). Ignoring.";
			return;
		}
		std::stringstream cultureStream(cultureBlob);
		// Later definitions (mods) override earlier ones. A culture redefined is a culture replaced, not merged.
		cultures[cultureName] = CultureParser(cultureStream, colorFactory);
	});

	cultureGroupsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& groupName, std::istream& theStream) {
		// Culture groups are names with modifiers attached. We need the names.
		const auto groupBlob = commonItems::stringOfItem(theStream).getString();
		if (groupBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Culture group " << groupName << " is not a block (" << groupBlob << "). Ignoring.";
			return;
		}
		cultureGroupNames.emplace(groupName);
	});

	languagesParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& languageName, std::istream& theStream) {
		const auto languageBlob = commonItems::stringOfItem(theStream).getString();
		if (languageBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Language " << languageName << " is not a block (" << languageBlob << "). Ignoring.";
			return;
		}
		std::stringstream languageStream(languageBlob);
		const LanguageParser newLanguage(languageStream, colorFactory);
		languages[languageName] = newLanguage;
		for (const auto& dialectName: newLanguage.getDialects() | std::views::keys)
			dialectLanguages[dialectName] = languageName;
	});

	languageFamiliesParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& familyName, std::istream& theStream) {
		const auto familyBlob = commonItems::stringOfItem(theStream).getString();
		if (familyBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Language family " << familyName << " is not a block (" << familyBlob << "). Ignoring.";
			return;
		}
		// Families are a color and nothing else. A language parser will do just fine for a color.
		std::stringstream familyStream(familyBlob);
		const LanguageParser newFamily(familyStream, colorFactory);
		languageFamilies[familyName] = newFamily.getColor();
	});
}

void EU5::CultureLoader::verifyCultures()
{
	// Only now, when everything is loaded, can we see what points to nothing. We don't drop cultures over this - a culture with no
	// group or language is still a culture pops can have, and the mappers can still map it by name.
	for (auto& [cultureName, culture]: cultures)
	{
		std::vector<std::string> saneGroups;
		for (const auto& group: culture.getCultureGroups())
		{
			if (cultureGroupNames.contains(group))
				saneGroups.emplace_back(group);
			else
				Log(LogLevel::Warning) << "Culture " << cultureName << " belongs to an unknown culture group " << group << ". Dropping the group.";
		}
		culture.setCultureGroups(saneGroups);

		if (culture.getLanguage().empty())
			Log(LogLevel::Warning) << "Culture " << cultureName << " speaks no language at all.";
		else if (!languages.contains(culture.getLanguage()) && !dialectLanguages.contains(culture.getLanguage()))
			Log(LogLevel::Warning) << "Culture " << cultureName << " speaks an unknown language " << culture.getLanguage() << ".";

		if (!culture.getColor())
		{
			if (const auto& language = getLanguage(cultureName); language && languages.at(*language).getColor())
			{
				Log(LogLevel::Warning) << "Culture " << cultureName << " has no color. Borrowing one from " << *language << ".";
				culture.setColor(*languages.at(*language).getColor());
			}
			else
			{
				Log(LogLevel::Warning) << "Culture " << cultureName << " has no color, and neither does its language. Vic3 side will have to improvise.";
			}
		}
	}

	for (const auto& [languageName, language]: languages)
		if (!language.getFamily().empty() && !languageFamilies.contains(language.getFamily()))
			Log(LogLevel::Warning) << "Language " << languageName << " belongs to an unknown language family " << language.getFamily() << ".";
}

std::optional<std::vector<std::string>> EU5::CultureLoader::getCultureGroups(const std::string& culture) const
{
	if (const auto& cultureItr = cultures.find(culture); cultureItr != cultures.end())
		return cultureItr->second.getCultureGroups();
	return std::nullopt;
}

std::set<std::string> EU5::CultureLoader::getCulturesInGroup(const std::string& cultureGroup) const
{
	std::set<std::string> toReturn;
	for (const auto& [cultureName, culture]: cultures)
		if (std::ranges::find(culture.getCultureGroups(), cultureGroup) != culture.getCultureGroups().end())
			toReturn.emplace(cultureName);
	return toReturn;
}

std::optional<std::string> EU5::CultureLoader::getLanguage(const std::string& culture) const
{
	const auto& cultureItr = cultures.find(culture);
	if (cultureItr == cultures.end() || cultureItr->second.getLanguage().empty())
		return std::nullopt;

	const auto& language = cultureItr->second.getLanguage();
	if (languages.contains(language))
		return language;
	if (const auto& dialectItr = dialectLanguages.find(language); dialectItr != dialectLanguages.end())
		return dialectItr->second;

	// A language we've never heard of. We could return it as is, but nothing downstream would know what to do with it.
	return std::nullopt;
}

std::optional<std::string> EU5::CultureLoader::getDialect(const std::string& culture) const
{
	if (const auto& cultureItr = cultures.find(culture); cultureItr != cultures.end() && dialectLanguages.contains(cultureItr->second.getLanguage()))
		return cultureItr->second.getLanguage();
	return std::nullopt;
}

std::optional<std::string> EU5::CultureLoader::getLanguageForDialect(const std::string& dialect) const
{
	if (const auto& dialectItr = dialectLanguages.find(dialect); dialectItr != dialectLanguages.end())
		return dialectItr->second;
	return std::nullopt;
}

std::optional<std::string> EU5::CultureLoader::getLanguageFamily(const std::string& language) const
{
	if (const auto& languageItr = languages.find(language); languageItr != languages.end() && !languageItr->second.getFamily().empty())
		return languageItr->second.getFamily();
	return std::nullopt;
}

std::optional<commonItems::Color> EU5::CultureLoader::getColor(const std::string& culture) const
{
	if (const auto& cultureItr = cultures.find(culture); cultureItr != cultures.end())
		return cultureItr->second.getColor();
	return std::nullopt;
}

void EU5::CultureLoader::clearAllRegisteredKeywords()
{
	clearRegisteredKeywords();
	cultureGroupsParser.clearRegisteredKeywords();
	languagesParser.clearRegisteredKeywords();
	languageFamiliesParser.clearRegisteredKeywords();
}
