#include "PopulationSetupMapping.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::PopulationSetupMapping::PopulationSetupMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::PopulationSetupMapping::registerKeys()
{
	registerKeyword("literacy", [this](std::istream& theStream) {
		literacy = commonItems::getDouble(theStream);
	});
	registerKeyword("relative_dev", [this](std::istream& theStream) {
		relativeDevelopment = commonItems::getDouble(theStream);
	});
	registerKeyword("effect", [this](std::istream& theStream) {
		effect = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, [](const std::string& key, std::istream& theStream) {
		Log(LogLevel::Warning) << "Population setup: a link has " << key << ", which we don't know. Skipping.";
		commonItems::ignoreItem(key, theStream);
	});
}
