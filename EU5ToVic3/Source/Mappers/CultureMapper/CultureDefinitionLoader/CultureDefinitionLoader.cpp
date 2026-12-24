#include "CultureDefinitionLoader.h"
#include "CommonRegexes.h"
#include "CultureDefinitionEntry.h"
#include "Helpers/DefinitionOperation.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <sstream>
#include <string>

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
		const auto [operation, cultureName] = helpers::splitDefinitionKey(cultureNameStr);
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
		helpers::applyDefinition(cultureDefinitions, operation, relDef, injectCultureDefinition, "culture definition");
	});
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
	target.taboos.insert(source.taboos.begin(), source.taboos.end());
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
