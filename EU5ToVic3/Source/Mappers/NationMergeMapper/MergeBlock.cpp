#include "MergeBlock.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::MergeBlock::MergeBlock(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::MergeBlock::registerKeys()
{
	registerKeyword("master", [this](std::istream& theStream) {
		masters.emplace_back(commonItems::getString(theStream));
	});
	registerKeyword("slave", [this](std::istream& theStream) {
		slaves.insert(commonItems::getString(theStream));
	});
	registerKeyword("region", [this](std::istream& theStream) {
		regions.insert(commonItems::getString(theStream));
	});
	registerKeyword("merge", [this](std::istream& theStream) {
		merge = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
