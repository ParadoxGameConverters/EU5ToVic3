#include "CultureDefinitionEntry.h"
#include "CommonRegexes.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include <algorithm>

namespace
{
std::string normalizeString(const std::string& input)
{
	auto toReturn = commonItems::normalizeUTF8Path(input);
	std::replace(toReturn.begin(), toReturn.end(), ' ', '_');
	std::replace(toReturn.begin(), toReturn.end(), '\'', '_');
	return toReturn;
}
} // namespace

mappers::CultureDefinitionEntry::CultureDefinitionEntry(std::istream& theStream, bool skipProcessing, bool skipExport)
{
	cultureDef.skipProcessing = skipProcessing;
	cultureDef.skipExport = skipExport;
	registerkeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureDefinitionEntry::loadNames(std::istream& theStream, std::set<std::string>& target)
{
	// Vanilla names are loc keys already. Names coming from Decentralized World (99_ files) are raw names, and need keys and locs made.
	for (const auto& name: commonItems::getStrings(theStream))
	{
		if (cultureDef.skipProcessing)
		{
			target.emplace(name);
		}
		else
		{
			auto dwName = "dw_" + normalizeString(name);
			target.emplace(dwName);
			cultureDef.nameLocBlock.emplace(dwName, name);
		}
	}
}

void mappers::CultureDefinitionEntry::registerkeys()
{
	ethStripper.registerRegex(R"(\d+)", [this](const std::string& unused, std::istream& theStream) {
		cultureDef.ethnicities.emplace(commonItems::getString(theStream));
	});
	ethStripper.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	registerKeyword("color", [this](std::istream& theStream) {
		try
		{
			cultureDef.color = commonItems::Color::Factory().getColor(theStream);
			cultureDef.hasColor = true;
		}
		catch (std::exception&)
		{
			// Broken colors are a generator problem, not a parser problem. Someone downstream will make one up.
		}
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		cultureDef.hasReligion = true;
		cultureDef.religion = commonItems::getString(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		cultureDef.hasLanguage = true;
		cultureDef.language = commonItems::getString(theStream);
	});
	registerKeyword("heritage", [this](std::istream& theStream) {
		cultureDef.hasHeritage = true;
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
		cultureDef.hasGraphics = true;
		cultureDef.graphics = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
