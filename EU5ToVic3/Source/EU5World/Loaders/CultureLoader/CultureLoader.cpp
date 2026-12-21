#include "CultureLoader.h"
#include "CommonRegexes.h"
#include "CultureManager/SaveCulture.h"
#include "LocationTemplate.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <fstream>
#include <ranges>
#include <sstream>

void EU5::CultureLoader::loadCultures(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);

	// Languages point at families, cultures at languages and groups. Nothing checks those pointers until all four are loaded, so any order
	// would do; this one goes from what is pointed at to what points.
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
							  << dialectLanguages.size() << " dialects and " << languageFamilyColors.size() << " language families loaded.";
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
	// and a "culture = none" comes to us as a lone value, which we skip.
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& cultureName, std::istream& theStream) {
		const CultureParser newCulture(theStream, colorFactory, "Culture " + cultureName);
		if (newCulture.foundScalar())
		{
			Log(LogLevel::Warning) << "Culture " << cultureName << " is not a block (" << *newCulture.getScalar() << "). Ignoring.";
			return;
		}
		// Later definitions (mods) override earlier ones. A culture redefined is a culture replaced, not merged.
		cultures[cultureName] = newCulture;
	});

	cultureGroupsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& groupName, std::istream& theStream) {
		// Culture groups are names with modifiers attached. We need the names.
		const commonItems::stringOfItem group(theStream);
		if (group.foundScalar())
		{
			Log(LogLevel::Warning) << "Culture group " << groupName << " is not a block (" << *group.getScalar() << "). Ignoring.";
			return;
		}
		cultureGroupNames.emplace(groupName);
	});

	languagesParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& languageName, std::istream& theStream) {
		const LanguageParser newLanguage(theStream, colorFactory, "Language " + languageName);
		if (newLanguage.foundScalar())
		{
			Log(LogLevel::Warning) << "Language " << languageName << " is not a block (" << *newLanguage.getScalar() << "). Ignoring.";
			return;
		}
		languages[languageName] = newLanguage;
		for (const auto& dialectName: newLanguage.getDialects() | std::views::keys)
			dialectLanguages[dialectName] = languageName;
	});

	languageFamiliesParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& familyName, std::istream& theStream) {
		// Families are a color and nothing else. A language parser will do just fine for a color.
		const LanguageParser newFamily(theStream, colorFactory, "Language family " + familyName);
		if (newFamily.foundScalar())
		{
			Log(LogLevel::Warning) << "Language family " << familyName << " is not a block (" << *newFamily.getScalar() << "). Ignoring.";
			return;
		}
		languageFamilyColors[familyName] = newFamily.getColor();
	});
}

void EU5::CultureLoader::verifyCultures()
{
	// Only now, when everything is loaded, can we see what points to nothing. We don't drop cultures over this - a culture with no
	// group or language is still a culture pops can have, and the mappers can still map it by name.
	for (auto& [cultureName, culture]: cultures)
	{
		verifyCultureGroups(cultureName, culture);
		verifyCultureLanguage(cultureName, culture);
		verifyCultureColor(cultureName, culture);
	}

	for (const auto& [languageName, language]: languages)
		if (!language.getFamily().empty() && !languageFamilyColors.contains(language.getFamily()))
			Log(LogLevel::Warning) << "Language " << languageName << " belongs to an unknown language family " << language.getFamily() << ".";
}

void EU5::CultureLoader::verifyCultureGroups(const std::string& cultureName, CultureParser& culture) const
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
}

void EU5::CultureLoader::verifyCultureLanguage(const std::string& cultureName, const CultureParser& culture) const
{
	if (culture.getLanguage().empty())
		Log(LogLevel::Warning) << "Culture " << cultureName << " speaks no language at all.";
	else if (!languages.contains(culture.getLanguage()) && !dialectLanguages.contains(culture.getLanguage()))
		Log(LogLevel::Warning) << "Culture " << cultureName << " speaks an unknown language " << culture.getLanguage() << ".";
}

void EU5::CultureLoader::verifyCultureColor(const std::string& cultureName, CultureParser& culture) const
{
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

void EU5::CultureLoader::injectSaveCultures(const std::map<int, std::shared_ptr<SaveCulture>>& saveCultures)
{
	// Cultures the game made at runtime aren't in the installation, so we build them from what the save says. Take the save's
	//		2087={ name="italian_group" culture_definition=acciaioli_bank_culture language=tuscan_dialect merged_culture_group=italian_group }
	// italian_group starts out as a copy of acciaioli_bank_culture, its culture_definition, and takes the save's language and color over
	// that one's. Because it came from merging the whole italian_group, that group goes first in its list of culture groups, ahead of
	// whatever groups acciaioli_bank_culture has. That way culture_map.txt rules with eu5group = italian_group catch it, and
	// getClosestCultureGroup keeps it with italian_group on a tie.
	auto counter = 0;
	auto rootless = 0;
	auto unknownGroups = 0;
	for (const auto& saveCulture: saveCultures | std::views::values)
	{
		if (!saveCulture || saveCulture->getName().empty() || cultures.contains(saveCulture->getName()))
			continue;

		CultureParser culture;
		if (const auto& definitionItr = cultures.find(saveCulture->getDefinition()); definitionItr != cultures.end())
			culture = definitionItr->second;
		else
		{
			Log(LogLevel::Debug) << "Save culture " << saveCulture->getName() << " stems from " << saveCulture->getDefinition()
										<< " which we don't know. It's going by its language alone.";
			++rootless;
		}

		if (!saveCulture->getLanguage().empty())
			culture.setLanguage(saveCulture->getLanguage());
		if (saveCulture->getColor())
			culture.setColor(*saveCulture->getColor());
		if (!putMergedCultureGroupFirst(culture, *saveCulture))
			++unknownGroups;

		cultures.emplace(saveCulture->getName(), culture);
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " save cultures joined the installation's.";
	if (rootless > 0)
		Log(LogLevel::Warning) << rootless << " save cultures stem from cultures we don't know. They go by their language alone.";
	if (unknownGroups > 0)
		Log(LogLevel::Warning) << unknownGroups << " save cultures merged culture groups we don't know.";
}

bool EU5::CultureLoader::putMergedCultureGroupFirst(CultureParser& culture, const SaveCulture& saveCulture) const
{
	if (const auto& mergedGroup = saveCulture.getMergedCultureGroup(); !mergedGroup.empty())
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
		{
			Log(LogLevel::Debug) << "Save culture " << saveCulture.getName() << " merged an unknown culture group " << mergedGroup << ".";
			return false;
		}
	}
	return true;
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

	// Fewest members wins, and on a tie the one listed first. In vanilla, breton is in celtic_group (6 cultures) and french_group (21), so
	// it's a Celt. mongolian_culture is in mongolian_group and steppe_group, 12 each, and goes with mongolian_group, listed first. A merged
	// culture lists the group it merged first, so it stays with it.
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
	Log(LogLevel::Info) << "<> " << locationNativeCultures.size() << " locations know their natives.";
}

void EU5::CultureLoader::loadNativeCultures(std::istream& theStream)
{
	nativesParser.registerRegex(commonItems::catchallRegex, [this](const std::string& location, std::istream& theStream) {
		const LocationTemplate locationTemplate(theStream);
		if (!locationTemplate.getCulture().empty()) // Lakes, seas and wastelands have nobody.
			locationNativeCultures[location] = locationTemplate.getCulture();
	});
	commonItems::absorbBOM(theStream); // Otherwise the first location carries the BOM in its name and nobody finds its natives.
	nativesParser.parseStream(theStream);
	nativesParser.clearRegisteredKeywords();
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

	// A language we've never heard of, so a broken or missing mod (verifyCultures already warned). The mapping files could still match it
	// by name, but we survive broken mods, we don't cater to them: the culture gets by on its culture groups.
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
