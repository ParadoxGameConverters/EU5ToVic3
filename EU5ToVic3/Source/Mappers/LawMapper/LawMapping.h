#ifndef LAW_MAPPING_H
#define LAW_MAPPING_H
#include "Parser.h"
#include <set>

/* One Vic3 law and what EU5 things vote for it. EU4ToVic3 voted with government forms, ideas and reforms. EU5 has government types,
 * laws with their policies, government reforms, estate privileges and societal values, so those are what we vote with.
 * Government type is a fallback vote, worth next to nothing, so that a country with nothing else to say still ends up somewhere sane.
 */

namespace mappers
{
class LawMapping: commonItems::parser
{
  public:
	LawMapping() = default;
	explicit LawMapping(std::istream& theStream);

	[[nodiscard]] const auto& getGovernments() const { return governments; }
	[[nodiscard]] const auto& getPolicies() const { return policies; }
	[[nodiscard]] const auto& getReforms() const { return reforms; }
	[[nodiscard]] const auto& getPrivileges() const { return privileges; }
	[[nodiscard]] const auto& getValues() const { return values; }
	[[nodiscard]] auto isOldWorldOnly() const { return oldWorldOnly; }

	// elements are EU5::Country::getGovernmentElements(): government type, laws, policies, reforms, privileges and value leanings.
	[[nodiscard]] double getScore(const std::string& government, const std::set<std::string>& elements) const;

  private:
	void registerKeys();

	std::set<std::string> governments;
	std::set<std::string> policies; // EU5 laws or policies, either will do.
	std::set<std::string> reforms;
	std::set<std::string> privileges;
	std::set<std::string> values; // societal value leanings: serfdom, free_subjects...
	bool oldWorldOnly = false;		// the game hides the law from colonies and new world countries.
};
} // namespace mappers

#endif // LAW_MAPPING_H
