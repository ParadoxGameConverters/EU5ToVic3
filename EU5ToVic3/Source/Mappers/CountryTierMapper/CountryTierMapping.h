#ifndef COUNTRY_TIER_MAPPING_H
#define COUNTRY_TIER_MAPPING_H
#include "Parser.h"

namespace mappers
{
class CountryTierMapping: commonItems::parser
{
  public:
	CountryTierMapping() = default;
	explicit CountryTierMapping(std::istream& theStream, std::string theName);

	[[nodiscard]] std::optional<std::string> matchTier(const std::string& incRank, size_t incSize, std::optional<size_t> incProvinces = std::nullopt) const;

  private:
	void registerKeys();

	std::string rank;							 // rank_county, rank_duchy, rank_kingdom, rank_empire; none means any rank
	std::optional<size_t> size;			 // most substates
	std::optional<size_t> sizeProvinces; // most Vic3 provinces
	std::string name;
};
} // namespace mappers

#endif // COUNTRY_TIER_MAPPING_H
