#ifndef COUNTRY_TIER_MAPPER_H
#define COUNTRY_TIER_MAPPER_H
#include "CountryTierMapping.h"
#include "Parser.h"
#include <filesystem>

/* EU5 ranks are named (rank_county, rank_duchy, rank_kingdom, rank_empire). Each link takes a rank, the most substates (size) and the most
 * Vic3 provinces (size_provinces) to a Vic3 tier; any of them can be left out, but not all. One list, first match wins. */

namespace mappers
{
class CountryTierMapper: commonItems::parser
{
  public:
	CountryTierMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> matchCountryTier(const std::string& rank, size_t size, std::optional<size_t> provinces = std::nullopt) const;

  private:
	void registerKeys();

	std::vector<CountryTierMapping> mappings;
};
} // namespace mappers

#endif // COUNTRY_TIER_MAPPER_H
