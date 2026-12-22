#ifndef LOC_KEY_REGISTRY_H
#define LOC_KEY_REGISTRY_H
#include <bit>
#include <cstdint>
#include <map>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_set>

namespace helpers
{
// Vic3 finds a text by the 32 bit MurmurHash3 of its key. Of two keys with the same hash it keeps one text and logs a
// "Localization key hash collision" ('sn_constitution' and 'R10' share 1606710141, so a converted R10 cost a ship its name).
[[nodiscard]] inline std::uint32_t locKeyHash(const std::string_view key)
{
	constexpr std::uint32_t first = 0xCC9E2D51U;
	constexpr std::uint32_t second = 0x1B873593U;
	// The little endian number in up to four bytes of the key.
	const auto wordAt = [key](const std::size_t start) {
		std::uint32_t word = 0;
		for (const char character: key.substr(start, 4) | std::views::reverse)
			word = word << 8U | static_cast<std::uint32_t>(static_cast<unsigned char>(character));
		return std::rotl(word * first, 15) * second;
	};

	std::uint32_t hash = 0;
	const auto whole = key.size() - key.size() % 4;
	for (std::size_t start = 0; start < whole; start += 4)
		hash = std::rotl(hash ^ wordAt(start), 13) * 5U + 0xE6546B64U;
	if (whole < key.size())
		hash ^= wordAt(whole);
	hash ^= static_cast<std::uint32_t>(key.size());
	hash ^= hash >> 16U;
	hash *= 0x85EBCA6BU;
	hash ^= hash >> 13U;
	hash *= 0xC2B2AE35U;
	return hash ^ hash >> 16U;
}

// The loc keys the game has, and those we make, so that none of ours takes the place of another.
class LocKeyRegistry
{
  public:
	void addKey(const std::string& key) { hashes.insert(locKeyHash(key)); }
	[[nodiscard]] bool isFree(const std::string& key) const { return !hashes.contains(locKeyHash(key)); }

	// The key itself where it is free, otherwise the key with underscores until it is. The same key always comes back the same.
	std::string claim(const std::string& key)
	{
		if (const auto claimedItr = claimed.find(key); claimedItr != claimed.end())
			return claimedItr->second;
		std::string freeKey(key);
		while (!isFree(freeKey))
			freeKey += '_';
		addKey(freeKey);
		claimed.emplace(key, freeKey);
		return freeKey;
	}

  private:
	std::unordered_set<std::uint32_t> hashes;
	std::map<std::string, std::string> claimed;
};
} // namespace helpers

#endif // LOC_KEY_REGISTRY_H
