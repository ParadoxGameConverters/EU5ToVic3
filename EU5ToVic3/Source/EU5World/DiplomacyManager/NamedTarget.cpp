#include "NamedTarget.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::NamedTarget::NamedTarget(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	targetParser.clearRegisteredKeywords();
}

void EU5::NamedTarget::registerKeys()
{
	registerKeyword("flag", [this](std::istream& theStream) {
		flag = commonItems::getString(theStream);
	});
	registerKeyword("target", [this](std::istream& theStream) {
		targetParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	targetParser.registerKeyword("object", [this](std::istream& theStream) {
		object = commonItems::getString(theStream);
	});
	targetParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
