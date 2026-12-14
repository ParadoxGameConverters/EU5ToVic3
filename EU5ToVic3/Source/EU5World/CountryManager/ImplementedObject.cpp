#include "ImplementedObject.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <sstream>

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

std::set<std::string> EU5::getImplementedObjects(std::istream& theStream)
{
	std::set<std::string> objects;
	for (const auto& blob: commonItems::blobList(theStream).getBlobs())
	{
		auto blobStream = std::stringstream(blob);
		if (const ImplementedObject implemented(blobStream); implemented.getObject())
			objects.emplace(*implemented.getObject());
	}
	return objects;
}
