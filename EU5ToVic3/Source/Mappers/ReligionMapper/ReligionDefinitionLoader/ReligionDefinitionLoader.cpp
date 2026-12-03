#include "ReligionDefinitionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionDefinitionEntry.h"
#include <sstream>

void mappers::ReligionDefinitionLoader::loadDefinitions(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading religion definitions.";
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/religions"))
	{
		if (fileName.extension() == ".txt")
			parseFile(fileName);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << religionDefinitions.size() << " definitions loaded.";
}

void mappers::ReligionDefinitionLoader::loadDefinitions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionDefinitionLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& religionKey, std::istream& theStream) {
		const auto religionBlob = commonItems::stringOfItem(theStream).getString();
		if (religionBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Religion definition " << religionKey << " is not a block (" << religionBlob << "). Ignoring.";
			return;
		}
		// blankMod ships REPLACE_OR_CREATE:nestorian and friends. The religion is still nestorian.
		auto religionName = religionKey;
		if (const auto colon = religionName.find(':'); colon != std::string::npos)
			religionName = religionName.substr(colon + 1);
		std::stringstream religionStream(religionBlob);
		auto relDef = ReligionDefinitionEntry(religionStream).getReligionDef();
		relDef.name = religionName;
		relDef.skipExport = true;						  // Whatever we read from disk is in the game already.
		religionDefinitions[religionName] = relDef; // Mods override.
	});
}

std::optional<mappers::ReligionDef> mappers::ReligionDefinitionLoader::getReligionDef(const std::string& religion) const
{
	if (const auto& religionItr = religionDefinitions.find(religion); religionItr != religionDefinitions.end())
		return religionItr->second;
	return std::nullopt;
}
