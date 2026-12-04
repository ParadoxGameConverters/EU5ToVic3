#include "ReligionEntry.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::ReligionEntry::ReligionEntry(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ReligionEntry::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("group", [this](std::istream& theStream) {
		group = commonItems::getString(theStream);
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Religion color is broken: " << e.what();
		}
	});
	registerKeyword("tags", [this](std::istream& theStream) {
		const auto& theTags = commonItems::getStrings(theStream);
		tags.insert(theTags.begin(), theTags.end());
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
