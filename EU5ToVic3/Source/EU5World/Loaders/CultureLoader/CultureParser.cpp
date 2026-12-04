#include "CultureParser.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

EU5::CultureParser::CultureParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CultureParser::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Culture color is broken: " << e.what();
		}
	});
	registerKeyword("tags", [this](std::istream& theStream) {
		const auto& theTags = commonItems::getStrings(theStream);
		tags.insert(theTags.begin(), theTags.end());
	});
	registerKeyword("culture_groups", [this](std::istream& theStream) {
		for (const auto& group: commonItems::getStrings(theStream))
			if (std::ranges::find(cultureGroups, group) == cultureGroups.end())
				cultureGroups.emplace_back(group);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
