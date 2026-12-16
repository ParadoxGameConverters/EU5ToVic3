#include "LanguageParser.h"
#include "CommonRegexes.h"
#include "LanguageNames.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <sstream>

EU5::LanguageParser::LanguageParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory, const std::string& description)
{
	registerKeys(colorFactory, description);
	parseStream(theStream);
	clearRegisteredKeywords();
	dialectsParser.clearRegisteredKeywords();
}

void EU5::LanguageParser::registerKeys(const commonItems::Color::Factory& colorFactory, const std::string& description)
{
	registerKeyword("color", [this, &colorFactory, &description](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << description << " color is broken: " << e.what();
		}
	});
	registerKeyword("family", [this](std::istream& theStream) {
		family = commonItems::getString(theStream);
	});
	registerKeyword("male_names", [this](std::istream& theStream) {
		const LanguageNames theNames(theStream);
		maleNames.insert(maleNames.end(), theNames.getNames().begin(), theNames.getNames().end());
	});
	registerKeyword("female_names", [this](std::istream& theStream) {
		const LanguageNames theNames(theStream);
		femaleNames.insert(femaleNames.end(), theNames.getNames().begin(), theNames.getNames().end());
	});
	registerKeyword("dynasty_names", [this](std::istream& theStream) {
		const LanguageNames theNames(theStream);
		dynastyNames.insert(dynastyNames.end(), theNames.getNames().begin(), theNames.getNames().end());
	});
	registerKeyword("lowborn", [this](std::istream& theStream) {
		const LanguageNames theNames(theStream);
		lowbornNames.insert(lowbornNames.end(), theNames.getNames().begin(), theNames.getNames().end());
	});
	registerKeyword("dialects", [this](std::istream& theStream) {
		dialectsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	dialectsParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& dialectName, std::istream& theStream) {
		// A dialect is a language block of its own, so it gets a LanguageParser of its own. From 00_france.txt:
		//		french_language = {
		//			color = map_FRA
		//			male_names = { name_adam name_alan ... }
		//			dialects = {
		//				french_language = { default = yes }
		//				norman_dialect = { patronym_prefix_son = "patronym_prefix_norman_son" ... }
		//				burgundian_dialect = {}
		//			}
		//		}
		// Most are empty, and take their names from the language (see CultureMapper::copyEU5Names).
		const auto dialect = std::make_shared<LanguageParser>(theStream, colorFactory, "Dialect " + dialectName);
		if (dialect->foundScalar())
		{
			Log(LogLevel::Warning) << "Dialect " << dialectName << " is not a block (" << *dialect->getScalar() << "). Ignoring.";
			return;
		}
		dialects[dialectName] = dialect;
	});
}
