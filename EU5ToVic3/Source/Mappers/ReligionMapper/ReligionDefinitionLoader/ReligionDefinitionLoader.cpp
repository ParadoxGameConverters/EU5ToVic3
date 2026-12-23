#include "ReligionDefinitionLoader.h"
#include "CommonRegexes.h"
#include "Helpers/DefinitionOperation.h"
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
		const auto [operation, religionName] = helpers::splitDefinitionKey(religionKey);
		const ReligionDefinitionEntry religionEntry(theStream, "Religion " + religionName);
		if (religionEntry.foundScalar())
		{
			Log(LogLevel::Warning) << "Religion definition " << religionKey << " is not a block (" << *religionEntry.getScalar() << "). Ignoring.";
			return;
		}
		auto relDef = religionEntry.getReligionDef();
		relDef.name = religionName;
		relDef.skipExport = true; // Whatever we read from disk is in the game already.
		helpers::applyDefinition(religionDefinitions, operation, relDef, injectReligionDefinition, "religion definition");
	});
}

void mappers::ReligionDefinitionLoader::injectReligionDefinition(ReligionDef& target, const ReligionDef& source)
{
	if (!source.texture.empty())
		target.texture = source.texture;
	if (!source.heritage.empty())
		target.heritage = source.heritage;
	if (source.color)
		target.color = source.color;
	target.taboos.insert(source.taboos.begin(), source.taboos.end());
}

std::optional<mappers::ReligionDef> mappers::ReligionDefinitionLoader::getReligionDef(const std::string& religion) const
{
	if (const auto& religionItr = religionDefinitions.find(religion); religionItr != religionDefinitions.end())
		return religionItr->second;
	return std::nullopt;
}
