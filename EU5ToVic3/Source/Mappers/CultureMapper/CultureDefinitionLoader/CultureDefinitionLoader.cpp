#include "CultureDefinitionLoader.h"
#include "CommonRegexes.h"
#include "CultureDefinitionEntry.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <array>
#include <sstream>
#include <string>
#include <string_view>

namespace
{
using Operation = mappers::CultureDefinitionOperation;

constexpr std::array<std::pair<std::string_view, Operation>, 6> operationPrefixes{{
	 {"INJECT:", Operation::Inject},
	 {"REPLACE:", Operation::Replace},
	 {"TRY_INJECT:", Operation::TryInject},
	 {"TRY_REPLACE:", Operation::TryReplace},
	 {"INJECT_OR_CREATE:", Operation::InjectOrCreate},
	 {"REPLACE_OR_CREATE:", Operation::ReplaceOrCreate},
}};

std::pair<Operation, std::string> determineOperationAndName(const std::string& cultureNameStr)
{
	for (const auto& [prefix, operation]: operationPrefixes)
	{
		if (cultureNameStr.starts_with(prefix))
			return {operation, cultureNameStr.substr(prefix.size())};
	}

	return {Operation::Assign, cultureNameStr};
}
} // namespace

void mappers::CultureDefinitionLoader::loadDefinitions(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading culture definitions.";
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/cultures"))
	{
		if (fileName.extension() != ".txt")
			continue;
		parseFile(fileName);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << cultureDefinitions.size() << " definitions loaded.";
}

void mappers::CultureDefinitionLoader::loadDefinitions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureDefinitionLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& cultureNameStr, std::istream& theStream) {
		const auto [operation, cultureName] = determineOperationAndName(cultureNameStr);
		// A "culture = none" from a broken mod comes to us as a lone value.
		const CultureDefinitionEntry cultureEntry(theStream, "Culture " + cultureName);
		if (cultureEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Culture definition " << cultureNameStr << " is not a block (" << *cultureEntry.getScalar() << "). Ignoring.";
			return;
		}
		auto relDef = cultureEntry.getCultureDef();
		relDef.name = cultureName;
		relDef.skipExport = true; // We don't replace common/cultures, whatever we read is in the game already.
		applyDefinition(operation, relDef);
	});
}

void mappers::CultureDefinitionLoader::applyDefinition(const Operation operation, const CultureDef& cultureDefinition)
{
	switch (operation)
	{
		case Operation::Assign:
		case Operation::ReplaceOrCreate:
			cultureDefinitions.insert_or_assign(cultureDefinition.name, cultureDefinition);
			return;
		case Operation::InjectOrCreate:
		case Operation::Inject:
		case Operation::TryInject:
			injectDefinition(operation, cultureDefinition);
			return;
		case Operation::Replace:
		case Operation::TryReplace:
			replaceDefinition(operation, cultureDefinition);
			return;
	}
}

void mappers::CultureDefinitionLoader::injectDefinition(const Operation operation, const CultureDef& cultureDefinition)
{
	// Into an existing definition. A missing one is created by INJECT_OR_CREATE, reported by INJECT and skipped by TRY_INJECT.
	if (const auto& existingDefinition = cultureDefinitions.find(cultureDefinition.name); existingDefinition != cultureDefinitions.end())
		injectCultureDefinition(existingDefinition->second, cultureDefinition);
	else if (operation == Operation::InjectOrCreate)
		cultureDefinitions.emplace(cultureDefinition.name, cultureDefinition);
	else if (operation == Operation::Inject)
		Log(LogLevel::Warning) << "INJECT requested for missing culture definition " << cultureDefinition.name << ".";
}

void mappers::CultureDefinitionLoader::replaceDefinition(const Operation operation, const CultureDef& cultureDefinition)
{
	// Over an existing definition. A missing one is reported by REPLACE and skipped by TRY_REPLACE.
	if (const auto& existingDefinition = cultureDefinitions.find(cultureDefinition.name); existingDefinition != cultureDefinitions.end())
		existingDefinition->second = cultureDefinition;
	else if (operation == Operation::Replace)
		Log(LogLevel::Warning) << "REPLACE requested for missing culture definition " << cultureDefinition.name << ".";
}

void mappers::CultureDefinitionLoader::injectCultureDefinition(mappers::CultureDef& target, const mappers::CultureDef& source)
{
	if (source.color)
		target.color = source.color;
	if (source.religion)
		target.religion = source.religion;
	if (source.language)
		target.language = source.language;
	if (source.heritage)
		target.heritage = source.heritage;
	if (source.graphics)
		target.graphics = source.graphics;

	target.obsessions.insert(source.obsessions.begin(), source.obsessions.end());
	target.traditions.insert(source.traditions.begin(), source.traditions.end());
	target.maleCommonFirstNames.insert(source.maleCommonFirstNames.begin(), source.maleCommonFirstNames.end());
	target.femaleCommonFirstNames.insert(source.femaleCommonFirstNames.begin(), source.femaleCommonFirstNames.end());
	target.commonLastNames.insert(source.commonLastNames.begin(), source.commonLastNames.end());
	target.nobleLastNames.insert(source.nobleLastNames.begin(), source.nobleLastNames.end());
	target.maleRegalFirstNames.insert(source.maleRegalFirstNames.begin(), source.maleRegalFirstNames.end());
	target.femaleRegalFirstNames.insert(source.femaleRegalFirstNames.begin(), source.femaleRegalFirstNames.end());
	target.regalLastNames.insert(source.regalLastNames.begin(), source.regalLastNames.end());
	target.ethnicities.insert(source.ethnicities.begin(), source.ethnicities.end());
}
