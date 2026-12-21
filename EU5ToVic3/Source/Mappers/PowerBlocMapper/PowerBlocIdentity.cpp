#include "PowerBlocIdentity.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::PowerBlocIdentity::PowerBlocIdentity(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::PowerBlocIdentity::registerKeys()
{
	registerKeyword("dlc_principle", [this](std::istream& theStream) {
		dlcPrinciple = commonItems::getString(theStream);
	});
	registerKeyword("names", [this](std::istream& theStream) {
		names = commonItems::getStrings(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
