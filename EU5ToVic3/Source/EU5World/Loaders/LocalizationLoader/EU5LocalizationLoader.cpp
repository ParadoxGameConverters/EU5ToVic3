#include "EU5LocalizationLoader.h"
#include "Log.h"
#include "Parser.h"
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;

void EU5::EU5LocalizationLoader::loadLocalizations(const commonItems::ModFilesystem& modFS)
{
	std::vector<fs::path> replaceFiles;

	// First read from all regular files, but do not replace localizations. Earlier word wins. A mod that redefines a key outside a
	// replace folder gets an error in the game's error.log for it, so we don't care which word that is: files come alphabetically by
	// path, whoever they belong to.
	for (const auto& folder: {"main_menu/localization", "in_game/localization"})
		for (const auto& file: modFS.GetAllFilesInFolderRecursive(folder))
		{
			if (file.extension() != ".yml")
				continue;
			if (isReplaceFile(file))
			{
				replaceFiles.emplace_back(file);
				continue;
			}
			readFromFile(file, false);
		}

	// Next, read from all files in replace folders to override existing localizations.
	for (const auto& file: replaceFiles)
		readFromFile(file, true);

	Log(LogLevel::Info) << "<> " << localizations.size() << " localization keys loaded.";
}

void EU5::EU5LocalizationLoader::loadLocalizations(std::istream& theStream)
{
	readFromStream(theStream, false);
}

void EU5::EU5LocalizationLoader::loadLocalizationsWithReplace(std::istream& theStream)
{
	readFromStream(theStream, true);
}

void EU5::EU5LocalizationLoader::readFromFile(const fs::path& fileName, const bool replace)
{
	std::ifstream locFile(fileName);
	if (!locFile.is_open())
	{
		Log(LogLevel::Warning) << "Could not open " << fileName.string() << " for reading. Skipping.";
		return;
	}
	readFromStream(locFile, replace);
	locFile.close();
}

void EU5::EU5LocalizationLoader::readFromStream(std::istream& theStream, const bool replace)
{
	std::string line;
	std::optional<std::string> language;

	// First proper line is the language, like "l_english:". We'll forgive a comment or an empty line or two before it.
	commonItems::absorbBOM(theStream);
	while (std::getline(theStream, line))
	{
		const auto firstChar = line.find_first_not_of(" \t\r");
		if (firstChar == std::string::npos || line[firstChar] == '#')
			continue;
		language = determineLanguageForFile(line.substr(firstChar));
		break;
	}
	if (!language)
		return;

	while (std::getline(theStream, line)) // Subsequent lines are ' KEY: "Text"'. A broken stream that never hits eof will not spin us forever.
	{
		const auto [key, value] = determineKeyLocalisationPair(line);
		if (key.empty() || value.empty())
			continue;

		if (replace)
			localizations[key][*language] = value;
		else
			localizations[key].emplace(*language, value); // this will fail if the language already has this key
	}
}

std::optional<std::map<std::string, std::string>> EU5::EU5LocalizationLoader::getTextInEachLanguage(const std::string& key) const
{
	const auto& keyFindIter = localizations.find(key);
	if (keyFindIter == localizations.end())
		return std::nullopt;
	else
		return keyFindIter->second;
}

std::optional<std::string> EU5::EU5LocalizationLoader::getTextForKey(const std::string& key, const std::string& language) const
{
	const auto& keyFindIter = localizations.find(key);
	if (keyFindIter == localizations.end())
		return std::nullopt;

	const auto& locMap = keyFindIter->second;
	if (locMap.contains(language))
		return locMap.at(language);
	if (locMap.contains("english"))
		return locMap.at("english");

	// If we don't have anything but korean, we might as well not respond.
	return std::nullopt;
}

std::optional<std::string> EU5::EU5LocalizationLoader::determineLanguageForFile(const std::string& text)
{
	if (text.size() < 2 || text[0] != 'l' || text[1] != '_')
		return std::nullopt;

	const size_t beginPos = 2;
	const auto endPos = text.find(':', beginPos);
	if (endPos == std::string::npos || endPos == beginPos)
		return std::nullopt;

	return text.substr(beginPos, endPos - beginPos);
}

std::pair<std::string, std::string> EU5::EU5LocalizationLoader::determineKeyLocalisationPair(const std::string& text)
{
	const auto keyBeginPos = text.find_first_not_of(" \t");
	if (keyBeginPos == std::string::npos || text[keyBeginPos] == '#')
		return {};

	const auto keyEndPos = text.find_first_of(':', keyBeginPos + 1);
	if (keyEndPos == std::string::npos)
		return {};

	// Keys have no spaces or quotes in them. A line whose "key" does is a text with a colon in it, not a localization.
	const auto key = text.substr(keyBeginPos, keyEndPos - keyBeginPos);
	if (key.find_first_of(" \t\"") != std::string::npos)
		return {};

	const auto quotePos = text.find_first_of('"', keyEndPos);
	if (quotePos == std::string::npos)
		return {};

	const auto localizationEndPos = text.find_last_of('"');
	if (localizationEndPos == quotePos)
		return {}; // A single quote: the value never ends, and the line can't be trusted.

	return {key, text.substr(quotePos + 1, localizationEndPos - quotePos - 1)};
}

bool EU5::EU5LocalizationLoader::isReplaceFile(const fs::path& fileName)
{
	// Only folders below "localization" count. Above it, a Steam library or a mod may be called anything, "replace" included.
	auto belowLocalization = false;
	for (const auto& component: fileName.parent_path())
	{
		if (belowLocalization && component == "replace")
			return true;
		if (component == "localization")
			belowLocalization = true;
	}
	return false;
}
