#include "CultureLoader.h"
#include "CommonRegexes.h"
#include "CultureManager/SaveCulture.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <fstream>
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

void EU5::CultureLoader::injectSaveCultures(const std::vector<std::shared_ptr<SaveCulture>>& saveCultures)
{
	// A save culture is its culture_definition (italian_group stems from some Tuscan one) with its own language and color. A merged one
	// also belongs to the group it merged, first and foremost, so that the group rules catch it whatever its definition says.
	auto counter = 0;
	for (const auto& saveCulture: saveCultures)
	{
		if (!saveCulture || saveCulture->getName().empty() || cultures.contains(saveCulture->getName()))
			continue;

		CultureParser culture;
		if (const auto& definitionItr = cultures.find(saveCulture->getDefinition()); definitionItr != cultures.end())
			culture = definitionItr->second;
		else
			Log(LogLevel::Warning) << "Save culture " << saveCulture->getName() << " stems from " << saveCulture->getDefinition()
										  << " which we don't know. It's going by its language alone.";

		if (!saveCulture->getLanguage().empty())
			culture.setLanguage(saveCulture->getLanguage());
		if (saveCulture->getColor())
			culture.setColor(*saveCulture->getColor());
		if (const auto& mergedGroup = saveCulture->getMergedCultureGroup(); !mergedGroup.empty())
		{
			if (cultureGroupNames.contains(mergedGroup))
			{
				std::vector<std::string> groups{mergedGroup};
				for (const auto& group: culture.getCultureGroups())
					if (group != mergedGroup)
						groups.emplace_back(group);
				culture.setCultureGroups(groups);
			}
			else
				Log(LogLevel::Warning) << "Save culture " << saveCulture->getName() << " merged an unknown culture group " << mergedGroup << ".";
		}

		cultures.emplace(saveCulture->getName(), culture);
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " save cultures joined the installation's.";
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

std::string EU5::CultureLoader::getClosestCultureGroup(const std::string& culture) const
{
	const auto& cultureItr = cultures.find(culture);
	if (cultureItr == cultures.end() || cultureItr->second.getCultureGroups().empty())
		return culture;

	// Fewest members wins, and on a tie the one listed first. A merged culture lists the group it merged first, so it stays with it.
	std::string closestGroup;
	auto closestSize = std::numeric_limits<size_t>::max();
	for (const auto& group: cultureItr->second.getCultureGroups())
		if (const auto size = getCulturesInGroup(group).size(); size < closestSize)
		{
			closestGroup = group;
			closestSize = size;
		}
	return closestGroup;
}

void EU5::CultureLoader::loadNativeCultures(const commonItems::ModFilesystem& modFS)
{
	const auto& file = modFS.GetActualFileLocation("in_game/map_data/location_templates.txt");
	if (!file)
	{
		Log(LogLevel::Warning) << "There is no in_game/map_data/location_templates.txt. We can't tell natives from newcomers, so nobody gets a neoculture.";
		return;
	}
	std::ifstream templatesStream(*file);
	if (!templatesStream.is_open())
	{
		Log(LogLevel::Warning) << "Could not open " << file->string() << ". We can't tell natives from newcomers, so nobody gets a neoculture.";
		return;
	}
	loadNativeCultures(templatesStream);
	templatesStream.close();
	Log(LogLevel::Info) << "<> " << nativeCultures.size() << " locations know their natives.";
}

void EU5::CultureLoader::loadNativeCultures(std::istream& theStream)
{
	// stockholm = { topography = flatland vegetation = grasslands climate = continental religion = catholic culture = swedish ... }
	std::string culture;
	parser templateParser;
	templateParser.registerKeyword("culture", [&culture](std::istream& stream) {
		culture = commonItems::getString(stream);
	});
	templateParser.IgnoreUnregisteredItems();

	parser locationsParser;
	locationsParser.registerRegex(commonItems::catchallRegex, [this, &culture, &templateParser](const std::string& location, std::istream& stream) {
		culture.clear();
		templateParser.parseStream(stream);
		if (!culture.empty()) // Lakes, seas and wastelands have nobody.
			nativeCultures[location] = culture;
	});
	locationsParser.parseStream(theStream);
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
