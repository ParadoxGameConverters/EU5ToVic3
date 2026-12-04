#include "TraitDefinitionLoader.h"
#include "CommonRegexes.h"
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
	registerRegex(commonItems::catchallRegex, [this](const std::string& traitName, std::istream& theStream) {
		// A "trait = yes" comes to us as a lone value.
		const TraitDefinitionEntry traitEntry(theStream);
		if (traitEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Discrimination trait " << traitName << " is not a block (" << *traitEntry.getScalar() << "). Ignoring.";
			return;
		}
		auto traitDef = traitEntry.getTraitDef();
		traitDef.name = traitName;
		traitDefinitions[traitName] = traitDef; // Mods override.
	});
}
