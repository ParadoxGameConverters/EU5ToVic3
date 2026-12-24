#include "CultureDefinitionEntry.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::CultureDefinitionEntry::CultureDefinitionEntry(std::istream& theStream, const std::string& description)
{
	registerKeys(description);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureDefinitionEntry::loadNames(std::istream& theStream, std::set<std::string>& target)
{
	// Loc keys, the game has the names.
	for (const auto& name: commonItems::getStrings(theStream))
		target.emplace(name);
}

void mappers::CultureDefinitionEntry::registerKeys(const std::string& description)
{
	ethStripper.registerRegex(R"(\d+)", [this](const std::string& unused, std::istream& theStream) {
		cultureDef.ethnicities.emplace(commonItems::getString(theStream));
	});
	ethStripper.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	registerKeyword("color", [this, &description](std::istream& theStream) {
		try
		{
			cultureDef.color = commonItems::Color::Factory().getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << description << " color is broken: " << e.what();
		}
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		cultureDef.religion = commonItems::getString(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		cultureDef.language = commonItems::getString(theStream);
	});
	registerKeyword("heritage", [this](std::istream& theStream) {
		cultureDef.heritage = commonItems::getString(theStream);
	});
	registerKeyword("traditions", [this](std::istream& theStream) {
		for (const auto& tradition: commonItems::getStrings(theStream))
			cultureDef.traditions.emplace(tradition);
	});
	registerKeyword("obsessions", [this](std::istream& theStream) {
		for (const auto& obsession: commonItems::getStrings(theStream))
			cultureDef.obsessions.emplace(obsession);
	});
	registerKeyword("taboos", [this](std::istream& theStream) {
		for (const auto& taboo: commonItems::getStrings(theStream))
			cultureDef.taboos.emplace(taboo);
	});
	registerKeyword("male_common_first_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.maleCommonFirstNames);
	});
	registerKeyword("female_common_first_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.femaleCommonFirstNames);
	});
	registerKeyword("noble_last_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.nobleLastNames);
	});
	registerKeyword("common_last_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.commonLastNames);
	});
	registerKeyword("male_regal_first_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.maleRegalFirstNames);
	});
	registerKeyword("female_regal_first_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.femaleRegalFirstNames);
	});
	registerKeyword("regal_last_names", [this](std::istream& theStream) {
		loadNames(theStream, cultureDef.regalLastNames);
	});
	registerKeyword("ethnicities", [this](std::istream& theStream) {
		ethStripper.parseStream(theStream);
	});
	registerKeyword("graphics", [this](std::istream& theStream) {
		cultureDef.graphics = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
