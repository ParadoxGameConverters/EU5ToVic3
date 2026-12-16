#include "FlagDefinitionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ScriptedVariables.h"
#include <fstream>
#include <set>
#include <sstream>

void EU5::FlagDefinitionLoader::loadFlagDefinitions(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& root: {"main_menu", "in_game"})
		for (const auto& file: modFS.GetAllFilesInFolder(std::string(root) + "/common/flag_definitions"))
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
	listParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << flagDefinitionLists.size() << " flag definition lists loaded.";
}

void EU5::FlagDefinitionLoader::loadFlagDefinitions(std::istream& theStream)
{
	std::stringstream script;
	script << theStream.rdbuf();
	std::stringstream resolvedStream(resolveScriptedVariables(script.str(), "flag definition stream"));
	registerKeys();
	parseStream(resolvedStream);
	clearRegisteredKeywords();
	listParser.clearRegisteredKeywords();
}

void EU5::FlagDefinitionLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& listName, std::istream& theStream) {
		currentDefinitions.clear();
		currentIncludes.clear();
		listParser.parseStream(theStream);
		flagDefinitionLists[listName] = currentDefinitions; // Mods override.
		includedLists[listName] = currentIncludes;
	});

	listParser.registerKeyword("flag_definition", [this](std::istream& theStream) {
		currentDefinitions.emplace_back(FlagDefinition(theStream));
	});
	listParser.registerKeyword("includes", [this](std::istream& theStream) {
		currentIncludes.emplace_back(commonItems::getString(theStream));
	});
	listParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> EU5::FlagDefinitionLoader::getCoAKey(const std::string& listName, const CoAContext& context) const
{
	if (!flagDefinitionLists.contains(listName))
		return std::nullopt;

	std::set<std::string> seenLists;
	std::vector<FlagDefinition> definitions;
	collectDefinitions(listName, seenLists, definitions);
	collectDefinitions("DEFAULT", seenLists, definitions);

	// Highest priority wins. On a tie, the first one written.
	const FlagDefinition* winner = nullptr;
	for (const auto& definition: definitions)
		if (definition.isValidFor(context) && (!winner || definition.getPriority() > winner->getPriority()))
			winner = &definition;

	if (winner)
		return winner->getCoA();
	return std::nullopt;
}

void EU5::FlagDefinitionLoader::collectDefinitions(const std::string& listName,
	 std::set<std::string>& seenLists,
	 std::vector<FlagDefinition>& definitions) const
{
	if (seenLists.contains(listName) || !flagDefinitionLists.contains(listName))
		return; // A list already taken, which also stops lists that include each other, or a list that doesn't exist.
	seenLists.emplace(listName);

	const auto& listDefinitions = flagDefinitionLists.at(listName);
	definitions.insert(definitions.end(), listDefinitions.begin(), listDefinitions.end());
	for (const auto& includedList: includedLists.at(listName))
		collectDefinitions(includedList, seenLists, definitions);
}
