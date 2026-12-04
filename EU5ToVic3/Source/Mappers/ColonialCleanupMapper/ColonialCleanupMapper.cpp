#include "ColonialCleanupMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::ColonialCleanupMapper::loadColonialCleanup(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << regions.size() << " colonial regions loaded for cleanup.";
}

void mappers::ColonialCleanupMapper::loadColonialCleanup(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ColonialCleanupMapper::registerKeys()
{
	registerKeyword("region", [this](std::istream& theStream) {
		regions.emplace(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
