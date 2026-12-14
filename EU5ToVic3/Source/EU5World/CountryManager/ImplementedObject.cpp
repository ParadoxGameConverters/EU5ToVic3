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
		// object="" is no object.
		if (auto theObject = commonItems::getString(theStream); !theObject.empty())
			object = std::move(theObject);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
