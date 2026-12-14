#ifndef COUNTRY_TIER_MAPPER_H
#define COUNTRY_TIER_MAPPER_H
#include "CountryTierMapping.h"
#include "Parser.h"
#include <filesystem>

/* EU5 ranks are named (rank_county, rank_duchy, rank_kingdom, rank_empire). Each link takes a rank, and optionally a largest size, to a
 * Vic3 tier. One list, first match wins. */

namespace mappers
{
class CountryTierMapper: commonItems::parser
{
  public:
	CountryTierMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> matchCountryTier(const std::string& rank, size_t size) const;

  private:
	void registerKeys();

	std::vector<CountryTierMapping> mappings;
};
} // namespace mappers

#endif // COUNTRY_TIER_MAPPER_H
