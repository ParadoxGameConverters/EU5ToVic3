#include "LanguageParser.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <sstream>

namespace
{
std::vector<std::string> getNames(std::istream& theStream)
{
	// Name lists can carry a weight = { value = 8 } block and a trigger = { ... } amid the names, and the same list can appear several
	// times with different weights and triggers. We don't care for either, and they certainly aren't names.
	std::vector<std::string> names;
	commonItems::parser nameParser;
	nameParser.registerKeyword("weight", commonItems::ignoreItem);
	nameParser.registerKeyword("trigger", commonItems::ignoreItem);
	nameParser.registerRegex(commonItems::stringRegex, [&names](const std::string& name, std::istream& unused) {
		names.emplace_back(name);
	});
	nameParser.registerRegex(commonItems::quotedStringRegex, [&names](const std::string& name, std::istream& unused) {
		names.emplace_back(commonItems::remQuotes(name));
	});
	nameParser.parseStream(theStream);
	return names;
}
} // namespace

EU5::LanguageParser::LanguageParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	dialectsParser.clearRegisteredKeywords();
}

void EU5::LanguageParser::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Language color is broken: " << e.what();
		}
	});
	registerKeyword("family", [this](std::istream& theStream) {
		family = commonItems::getString(theStream);
	});
	registerKeyword("male_names", [this](std::istream& theStream) {
		const auto& names = getNames(theStream);
		maleNames.insert(maleNames.end(), names.begin(), names.end());
	});
	registerKeyword("female_names", [this](std::istream& theStream) {
		const auto& names = getNames(theStream);
		femaleNames.insert(femaleNames.end(), names.begin(), names.end());
	});
	registerKeyword("dynasty_names", [this](std::istream& theStream) {
		const auto& names = getNames(theStream);
		dynastyNames.insert(dynastyNames.end(), names.begin(), names.end());
	});
	registerKeyword("lowborn", [this](std::istream& theStream) {
		const auto& names = getNames(theStream);
		lowbornNames.insert(lowbornNames.end(), names.begin(), names.end());
	});
	registerKeyword("dialects", [this](std::istream& theStream) {
		dialectsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	dialectsParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& dialectName, std::istream& theStream) {
		const auto dialectBlob = commonItems::stringOfItem(theStream).getString();
		if (dialectBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Dialect " << dialectName << " is not a block (" << dialectBlob << "). Ignoring.";
			return;
		}
		// A bit of recursion is good for the soul.
		std::stringstream dialectStream(dialectBlob);
		dialects[dialectName] = std::make_shared<LanguageParser>(dialectStream, colorFactory);
	});
}
