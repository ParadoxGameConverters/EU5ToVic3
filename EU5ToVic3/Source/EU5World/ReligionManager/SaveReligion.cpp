#include "SaveReligion.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::SaveReligion::SaveReligion(std::istream& theStream, const int theID): religionID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	if (name.empty())
		name = definition;
}

void EU5::SaveReligion::registerKeys()
{
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("definition", [this](std::istream& theStream) {
		definition = commonItems::getString(theStream);
	});
	registerKeyword("group", [this](std::istream& theStream) {
		group = commonItems::getString(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("color", [this](std::istream& theStream) {
		try
		{
			color = commonItems::Color::Factory().getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Religion " << religionID << " has a broken color: " << e.what();
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
