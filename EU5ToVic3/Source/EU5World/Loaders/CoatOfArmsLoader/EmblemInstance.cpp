#include "EmblemInstance.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::EmblemInstance::EmblemInstance(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::EmblemInstance::registerKeys()
{
	registerKeyword("position", [this](std::istream& theStream) {
		position = commonItems::getDoubles(theStream);
	});
	registerKeyword("scale", [this](std::istream& theStream) {
		scale = commonItems::getDoubles(theStream);
	});
	registerKeyword("offset", [this](std::istream& theStream) {
		offset = commonItems::getDoubles(theStream);
	});
	registerKeyword("rotation", [this](std::istream& theStream) {
		rotation = commonItems::getDouble(theStream);
	});
	registerKeyword("depth", [this](std::istream& theStream) {
		depth = commonItems::getDouble(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
