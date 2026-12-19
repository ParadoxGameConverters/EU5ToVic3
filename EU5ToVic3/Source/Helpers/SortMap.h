#ifndef SORT_MAP_H
#define SORT_MAP_H
#include <algorithm>
#include <functional>
#include <map>
#include <ranges>
#include <string>
#include <vector>

namespace helpers
{
// The map's keys ordered by their values, highest first. Pass std::ranges::less{} for lowest first.
template <typename Value, typename Comparator = std::ranges::greater>
[[nodiscard]] std::vector<std::string> sortMap(const std::map<std::string, Value>& theMap, Comparator comparator = {})
{
	std::vector<std::pair<std::string, Value>> pairs(theMap.begin(), theMap.end());
	std::ranges::sort(pairs, comparator, &std::pair<std::string, Value>::second);

	std::vector<std::string> sorted;
	for (const auto& key: pairs | std::views::keys)
		sorted.emplace_back(key);
	return sorted;
}
} // namespace helpers

#endif // SORT_MAP_H
