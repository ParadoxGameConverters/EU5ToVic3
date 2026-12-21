#include "CoastalMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CoastalMapper::loadAdjacencies(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading Physical Province Adjacencies.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << adjacencies.size() << " adjacencies.";
}

void mappers::CoastalMapper::loadAdjacencies(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CoastalMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& sourceProvince, std::istream& theStream) {
		auto targets = commonItems::getStrings(theStream);
		adjacencies.emplace(sourceProvince, std::set<std::string>());
		adjacencies.at(sourceProvince).insert(targets.begin(), targets.end());
	});
}

void mappers::CoastalMapper::addAdjacencies(const std::map<std::string, std::set<std::string>>& moreAdjacencies)
{
	for (const auto& [location, neighbors]: moreAdjacencies)
		adjacencies[location].insert(neighbors.begin(), neighbors.end());
}

std::set<std::string> mappers::CoastalMapper::getAdjacencies(const std::string& province) const
{
	if (adjacencies.contains(province))
		return adjacencies.at(province);
	return std::set<std::string>{};
}
