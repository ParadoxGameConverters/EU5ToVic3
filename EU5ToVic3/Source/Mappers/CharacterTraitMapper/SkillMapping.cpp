#include "SkillMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <numeric>

mappers::SkillMapping::SkillMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::SkillMapping::registerKeys()
{
	registerKeyword("sum", [this](std::istream& theStream) {
		sum = commonItems::getInt(theStream);
	});
	registerKeyword("prim", [this](std::istream& theStream) {
		primary = commonItems::getString(theStream);
	});
	registerKeyword("trait", [this](std::istream& theStream) {
		trait = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::SkillMapping::matchTrait(const std::vector<int>& stats) const
{
	if (std::accumulate(stats.begin(), stats.end(), 0) < sum)
		return std::nullopt;
	if (primary && !primaryIsHighest(stats, *primary))
		return std::nullopt;
	return trait;
}

bool mappers::SkillMapping::primaryIsHighest(const std::vector<int>& stats, const std::string& primary)
{
	// Skills come as adm, dip, mil. The primary one must beat both others outright.
	static const std::vector<std::string> skillNames = {"adm", "dip", "mil"};
	const auto& primaryItr = std::ranges::find(skillNames, primary);
	if (primaryItr == skillNames.end() || stats.size() != skillNames.size())
		return false;

	const auto primaryStat = stats[std::distance(skillNames.begin(), primaryItr)];
	return std::ranges::count_if(stats, [primaryStat](const int stat) {
		return stat >= primaryStat;
	}) == 1;
}
