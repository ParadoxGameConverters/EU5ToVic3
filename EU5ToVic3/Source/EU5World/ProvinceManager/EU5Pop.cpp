#include "EU5Pop.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Pop::Pop(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

EU5::Pop::Pop(std::string theType, std::string theCulture, std::string theReligion, const double theSize):
	 type(std::move(theType)),
	 culture(std::move(theCulture)),
	 religion(std::move(theReligion)),
	 size(theSize)
{
}

void EU5::Pop::registerKeys()
{
	// PROVISIONAL keys until we see an actual save.
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		culture = commonItems::getString(theStream);
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religion = commonItems::getString(theStream);
	});
	registerKeyword("size", [this](std::istream& theStream) {
		size = commonItems::getDouble(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
