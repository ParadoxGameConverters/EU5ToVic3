#include "CountrySetup.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "ParserHelpers.h"

EU5::CountrySetup::CountrySetup(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CountrySetup::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = NamedColorLoader::readColor(theStream, colorFactory);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Country color is broken: " << e.what();
		}
	});
	registerKeyword("color2", [this, &colorFactory](std::istream& theStream) {
		try
		{
			secondaryColor = NamedColorLoader::readColor(theStream, colorFactory);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Country secondary color is broken: " << e.what();
		}
	});
	registerKeyword("culture_definition", [this](std::istream& theStream) {
		culture = commonItems::getString(theStream);
	});
	registerKeyword("tag", [this](std::istream& theStream) {
		tag = commonItems::getString(theStream);
	});
	registerKeyword("religion_definition", [this](std::istream& theStream) {
		religion = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
