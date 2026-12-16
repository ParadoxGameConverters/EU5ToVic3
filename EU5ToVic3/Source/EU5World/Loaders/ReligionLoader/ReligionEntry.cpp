#include "ReligionEntry.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::ReligionEntry::ReligionEntry(std::istream& theStream, const commonItems::Color::Factory& colorFactory, const std::string& description)
{
	registerKeys(colorFactory, description);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ReligionEntry::registerKeys(const commonItems::Color::Factory& colorFactory, const std::string& description)
{
	registerKeyword("group", [this](std::istream& theStream) {
		group = commonItems::getString(theStream);
	});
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
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
