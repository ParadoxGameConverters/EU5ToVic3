#include "CoatOfArmsLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ScriptedVariables.h"
#include <fstream>
#include <sstream>

void EU5::CoatOfArmsLoader::loadCoatsOfArms(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& root: {"main_menu", "in_game"})
		for (const auto& file: modFS.GetAllFilesInFolder(std::string(root) + "/common/coat_of_arms/coat_of_arms"))
		{
			if (file.extension() != ".txt")
				continue;
			std::ifstream fileStream(file);
			std::stringstream script;
			script << fileStream.rdbuf();
			std::stringstream resolvedStream(resolveScriptedVariables(script.str(), file.string()));
			commonItems::absorbBOM(resolvedStream);
			parseStream(resolvedStream);
		}
	clearRegisteredKeywords();

	// Only the script is loaded here. Which textures the coats draw with, and where Vic3 gets them from, is FlagCrafter's business.
	Log(LogLevel::Info) << "<> " << coatsOfArms.size() << " coats of arms loaded.";
}

void EU5::CoatOfArmsLoader::loadCoatsOfArms(std::istream& theStream)
{
	std::stringstream script;
	script << theStream.rdbuf();
	std::stringstream resolvedStream(resolveScriptedVariables(script.str(), "coat of arms stream"));
	registerKeys();
	parseStream(resolvedStream);
	clearRegisteredKeywords();
}

void EU5::CoatOfArmsLoader::loadDynamicCoatsOfArms(std::istream& theStream)
{
	registerDynamicKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
	nameMapParser.clearRegisteredKeywords();

	auto counter = 0;
	for (const auto& [name, ID]: dynamicNames)
	{
		if (const auto& coaItr = dynamicCoatsOfArms.find(ID); coaItr != dynamicCoatsOfArms.end())
		{
			coatsOfArms[name] = coaItr->second;
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "Save's coat of arms " << name << " points to " << ID << ", which isn't there. Ignoring.";
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " coats of arms made up during play.";
}

std::shared_ptr<EU5::CoatOfArms> EU5::CoatOfArmsLoader::getCoatOfArms(const std::string& key) const
{
	if (const auto& coaItr = coatsOfArms.find(key); coaItr != coatsOfArms.end())
		return coaItr->second;
	return nullptr;
}

void EU5::CoatOfArmsLoader::registerKeys()
{
	registerKeyword("template", commonItems::ignoreItem); // Random generation templates. Not coats, and no country uses them.
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		const auto coa = std::make_shared<CoatOfArms>(theStream, "Coat of arms " + key);
		if (coa->foundScalar())
		{
			Log(LogLevel::Warning) << "Coat of arms " << key << " is not a block (" << *coa->getScalar() << "). Ignoring.";
			return;
		}
		coatsOfArms[key] = coa; // Mods override.
	});
}

void EU5::CoatOfArmsLoader::registerDynamicKeys()
{
	registerKeyword("coat_of_arms_manager_database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerKeyword("coat_of_arms_manager_name_map", [this](std::istream& theStream) {
		nameMapParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& ID, std::istream& theStream) {
		// Coats nobody uses any more may be left as 123=none: a lone value where the block should be.
		const auto coa = std::make_shared<CoatOfArms>(theStream, "Save's coat of arms " + ID);
		if (coa->foundScalar())
			return;
		dynamicCoatsOfArms[std::stoll(ID)] = coa;
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	nameMapParser.registerRegex(commonItems::catchallRegex, [this](const std::string& name, std::istream& theStream) {
		const auto ID = commonItems::getString(theStream);
		try
		{
			dynamicNames[name] = std::stoll(ID);
		}
		catch (const std::exception&)
		{
			Log(LogLevel::Warning) << "Save's coat of arms " << name << " has a nonsensical ID " << ID << ". Ignoring.";
		}
	});
}
