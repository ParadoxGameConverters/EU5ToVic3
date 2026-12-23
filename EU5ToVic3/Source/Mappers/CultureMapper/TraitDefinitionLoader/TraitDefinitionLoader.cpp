#include "TraitDefinitionLoader.h"
#include "CommonRegexes.h"
#include "Helpers/DefinitionOperation.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "TraitDefinitionEntry.h"
#include <sstream>

void mappers::TraitDefinitionLoader::loadDefinitions(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading discrimination trait definitions.";
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/discrimination_traits"))
	{
		if (fileName.extension() != ".txt")
			continue;

		parseFile(fileName);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << traitDefinitions.size() << " definitions loaded.";
}

void mappers::TraitDefinitionLoader::loadDefinitions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TraitDefinitionLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& traitKey, std::istream& theStream) {
		const auto [operation, traitName] = helpers::splitDefinitionKey(traitKey);
		// A "trait = yes" comes to us as a lone value.
		const TraitDefinitionEntry traitEntry(theStream);
		if (traitEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Discrimination trait " << traitKey << " is not a block (" << *traitEntry.getScalar() << "). Ignoring.";
			return;
		}
		auto traitDef = traitEntry.getTraitDef();
		traitDef.name = traitName;
		helpers::applyDefinition(traitDefinitions, operation, traitDef, injectTraitDefinition, "discrimination trait");
	});
}

void mappers::TraitDefinitionLoader::injectTraitDefinition(TraitDef& target, const TraitDef& source)
{
	// A trait is of one type only, so a new type takes the place of the old one.
	if (source.isHeritage || source.isLanguage || source.isTradition)
	{
		target.isHeritage = source.isHeritage;
		target.isLanguage = source.isLanguage;
		target.isTradition = source.isTradition;
	}
	if (!source.traitGroup.empty())
		target.traitGroup = source.traitGroup;
}
