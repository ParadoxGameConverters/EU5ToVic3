#include "SubjectType.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

V3::SubjectType::SubjectType(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::SubjectType::registerKeys()
{
	registerKeyword("can_start_own_diplomatic_plays", [this](std::istream& theStream) {
		startsPlays = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
