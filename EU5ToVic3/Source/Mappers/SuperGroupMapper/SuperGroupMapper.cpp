#include "SuperGroupMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "SuperGroupParser.h"
#include <filesystem>

void mappers::SuperGroupMapper::loadSuperGroups(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing starting supergroups.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << superGroups.size() << " supergroups loaded.";
}

void mappers::SuperGroupMapper::loadSuperGroups(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::SuperGroupMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& superGroupName, std::istream& theStream) {
		const SuperGroupParser newContinentsBlock(theStream);
		superGroups.emplace(superGroupName, newContinentsBlock.getContinentNames());
	});
}

std::optional<std::string> mappers::SuperGroupMapper::getGroupForContinent(const std::string& continentName) const
{
	for (const auto& [superGroupName, superGroup]: superGroups)
		if (superGroup.contains(continentName))
			return superGroupName;
	return std::nullopt;
}
