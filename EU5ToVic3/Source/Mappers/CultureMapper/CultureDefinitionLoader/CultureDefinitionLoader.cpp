#include "CultureDefinitionLoader.h"
#include "CommonRegexes.h"
#include "CultureDefinitionEntry.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <array>
#include <sstream>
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

const char* toString(const Operation operation)
{
	switch (operation)
	{
		case Operation::Assign:
			return "assignment";
		case Operation::Inject:
			return "INJECT";
		case Operation::Replace:
			return "REPLACE";
		case Operation::TryInject:
			return "TRY_INJECT";
		case Operation::TryReplace:
			return "TRY_REPLACE";
		case Operation::InjectOrCreate:
			return "INJECT_OR_CREATE";
		case Operation::ReplaceOrCreate:
			return "REPLACE_OR_CREATE";
	}

	return "unknown operation";
}
} // namespace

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

	target.operation = Operation::Assign;
}

void mappers::CultureDefinitionLoader::materializeCultureDefinition(mappers::CultureDef& cultureDefinition)
{
	cultureDefinition.operation = Operation::Assign;
}

void mappers::CultureDefinitionLoader::applyDefinition(CultureDef cultureDefinition)
{
	switch (cultureDefinition.operation)
	{
		case Operation::Assign:
		case Operation::ReplaceOrCreate: {
			const auto cultureName = cultureDefinition.name;
			materializeCultureDefinition(cultureDefinition);
			cultureDefinitions.insert_or_assign(cultureName, std::move(cultureDefinition));
			return;
		}
		case Operation::InjectOrCreate:
		case Operation::Inject:
		case Operation::TryInject:
			injectDefinition(std::move(cultureDefinition));
			return;
		case Operation::Replace:
		case Operation::TryReplace:
			replaceDefinition(std::move(cultureDefinition));
			return;
	}
}

void mappers::CultureDefinitionLoader::injectDefinition(CultureDef cultureDefinition)
{
	// Into an existing definition. A missing one is created by INJECT_OR_CREATE, reported by INJECT and skipped by TRY_INJECT.
	const auto cultureName = cultureDefinition.name;
	const auto operation = cultureDefinition.operation;
	if (const auto& existingDefinition = cultureDefinitions.find(cultureName); existingDefinition != cultureDefinitions.end())
		injectCultureDefinition(existingDefinition->second, cultureDefinition);
	else if (operation == Operation::InjectOrCreate)
	{
		materializeCultureDefinition(cultureDefinition);
		cultureDefinitions.emplace(cultureName, std::move(cultureDefinition));
	}
	else if (operation == Operation::Inject)
		Log(LogLevel::Warning) << toString(operation) << " requested for missing culture definition " << cultureName << ".";
}

void mappers::CultureDefinitionLoader::replaceDefinition(CultureDef cultureDefinition)
{
	// Over an existing definition. A missing one is reported by REPLACE and skipped by TRY_REPLACE.
	const auto cultureName = cultureDefinition.name;
	const auto operation = cultureDefinition.operation;
	if (const auto& existingDefinition = cultureDefinitions.find(cultureName); existingDefinition != cultureDefinitions.end())
	{
		materializeCultureDefinition(cultureDefinition);
		existingDefinition->second = std::move(cultureDefinition);
	}
	else if (operation == Operation::Replace)
		Log(LogLevel::Warning) << toString(operation) << " requested for missing culture definition " << cultureName << ".";
}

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
		relDef.operation = operation;
		relDef.name = cultureName;
		relDef.skipExport = true; // We don't replace common/cultures, whatever we read is in the game already.
		applyDefinition(std::move(relDef));
	});
}
