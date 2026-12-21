#include "PowerBlocPrincipleGroup.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

V3::PowerBlocPrincipleGroup::PowerBlocPrincipleGroup(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::PowerBlocPrincipleGroup::registerKeys()
{
	registerKeyword("primary_for_identity", [this](std::istream& theStream) {
		primaryIdentity = commonItems::getString(theStream);
	});
	registerKeyword("levels", [this](std::istream& theStream) {
		levels = commonItems::getStrings(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
