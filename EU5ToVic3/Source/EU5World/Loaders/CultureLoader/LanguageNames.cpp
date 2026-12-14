#include "LanguageNames.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::LanguageNames::LanguageNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::LanguageNames::registerKeys()
{
	registerKeyword("weight", commonItems::ignoreItem);
	registerKeyword("trigger", commonItems::ignoreItem);
	registerRegex(commonItems::stringRegex, [this](const std::string& name, std::istream& unused) {
		names.emplace_back(name);
	});
	registerRegex(commonItems::quotedStringRegex, [this](const std::string& name, std::istream& unused) {
		names.emplace_back(commonItems::remQuotes(name));
	});
}
