#include "MergeBlock.h"
#include "CommonRegexes.h"
#include "Log.h"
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
	registerRegex(commonItems::catchallRegex, [](const std::string& key, std::istream& theStream) {
		Log(LogLevel::Warning) << "Merge nations: a block has " << key << ", which we don't know. Skipping.";
		commonItems::ignoreItem(key, theStream);
	});
}
