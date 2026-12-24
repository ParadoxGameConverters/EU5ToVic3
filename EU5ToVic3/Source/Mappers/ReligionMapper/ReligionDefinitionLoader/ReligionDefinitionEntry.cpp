#include "ReligionDefinitionEntry.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::ReligionDefinitionEntry::ReligionDefinitionEntry(std::istream& theStream, const std::string& description)
{
	registerKeys(description);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionDefinitionEntry::registerKeys(const std::string& description)
{
	registerKeyword("icon", [this](std::istream& theStream) {
		religionDef.texture = commonItems::getString(theStream);
	});
	registerKeyword("heritage", [this](std::istream& theStream) {
		religionDef.heritage = commonItems::getString(theStream);
	});
	registerKeyword("color", [this, &description](std::istream& theStream) {
		try
		{
			religionDef.color = commonItems::Color::Factory().getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << description << " color is broken: " << e.what();
		}
	});
	registerKeyword("taboos", [this](std::istream& theStream) {
		for (const auto& taboo: commonItems::getStrings(theStream))
			religionDef.taboos.emplace(taboo);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
