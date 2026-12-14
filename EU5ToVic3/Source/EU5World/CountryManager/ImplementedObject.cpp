#include "ImplementedObject.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::ImplementedObject::ImplementedObject(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ImplementedObject::registerKeys()
{
	registerKeyword("object", [this](std::istream& theStream) {
		object = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
