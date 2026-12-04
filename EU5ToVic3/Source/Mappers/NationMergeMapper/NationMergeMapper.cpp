#include "NationMergeMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

void mappers::NationMergeMapper::loadNationMerge(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	const auto enabled = std::ranges::count_if(mergeBlocks, [](const auto& block) {
		return block.shouldMerge();
	});
	Log(LogLevel::Info) << "<> " << mergeBlocks.size() << " nation merges loaded, " << enabled << " of them enabled.";
}

void mappers::NationMergeMapper::loadNationMerge(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NationMergeMapper::registerKeys()
{
	registerKeyword("merge_shogunate", [this](std::istream& theStream) {
		mergeShogunate = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("shogunate_master", [this](std::istream& theStream) {
		shogunateMaster = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		mergeBlocks.emplace_back(MergeBlock(theStream));
	});
}
