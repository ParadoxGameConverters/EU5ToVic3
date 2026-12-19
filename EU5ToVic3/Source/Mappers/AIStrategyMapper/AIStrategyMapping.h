#ifndef AI_STRATEGY_MAPPING_H
#define AI_STRATEGY_MAPPING_H
#include "Parser.h"

namespace V3
{
class ClayManager;
class Country;
} // namespace V3

namespace mappers
{
class AIStrategyMapping: commonItems::parser
{
  public:
	AIStrategyMapping() = default;
	explicit AIStrategyMapping(std::istream& theStream);

	[[nodiscard]] auto isOverride() const { return override; }
	[[nodiscard]] int matchStrategy(const V3::Country& country, const V3::ClayManager& clayManager) const;

  private:
	void registerKeys();

	[[nodiscard]] int lawScore(const V3::Country& country) const;
	[[nodiscard]] int capitalScore(const V3::Country& country, const V3::ClayManager& clayManager) const;
	[[nodiscard]] int standingScore(const V3::Country& country) const;
	[[nodiscard]] int societalValueScore(const V3::Country& country) const;

	parser lawsParser;
	parser capitalParser;
	parser valuesParser;

	std::map<std::string, int> laws;
	std::map<std::string, int> capitalRegions;
	std::map<std::string, int> values; // EU5 societal value leanings: serfdom, free_subjects...
	std::optional<int> gp;
	std::optional<int> notGP;
	std::optional<int> hremperor;
	std::optional<int> cemperor;
	bool override = false;
};
} // namespace mappers

#endif // AI_STRATEGY_MAPPING_H