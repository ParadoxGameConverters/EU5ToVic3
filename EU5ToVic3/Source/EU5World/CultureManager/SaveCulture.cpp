#include "SaveCulture.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::SaveCulture::SaveCulture(std::istream& theStream, const int theID): cultureID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	// A nameless culture is of no use to anyone, but its definition might be.
	if (name.empty())
		name = definition;
}

void EU5::SaveCulture::registerKeys()
{
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("culture_definition", [this](std::istream& theStream) {
		definition = commonItems::getString(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("merged_culture_group", [this](std::istream& theStream) {
		mergedCultureGroup = commonItems::getString(theStream);
	});
	registerKeyword("size", [this](std::istream& theStream) {
		size = commonItems::getDouble(theStream);
	});
	registerKeyword("color", [this](std::istream& theStream) {
		try
		{
			color = commonItems::Color::Factory().getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Culture " << cultureID << " has a broken color: " << e.what();
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
