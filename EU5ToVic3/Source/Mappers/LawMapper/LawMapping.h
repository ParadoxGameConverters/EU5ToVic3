#ifndef LAW_MAPPING_H
#define LAW_MAPPING_H
#include "Parser.h"
#include <set>

/* One Vic3 law and what EU5 things vote for it: government types, laws with their policies, government reforms, estate privileges and
 * societal values.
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
	[[nodiscard]] const auto& getRequiredGovernments() const { return requiredGovernments; }
	[[nodiscard]] const auto& getPolicies() const { return policies; }
	[[nodiscard]] const auto& getReforms() const { return reforms; }
	[[nodiscard]] const auto& getPrivileges() const { return privileges; }
	[[nodiscard]] const auto& getValues() const { return values; }
	[[nodiscard]] auto isOldWorldOnly() const { return oldWorldOnly; }
	[[nodiscard]] auto isFrontierOnly() const { return frontierOnly; }
	[[nodiscard]] const auto& getReligions() const { return religions; }
	[[nodiscard]] const auto& getTags() const { return tags; }
	[[nodiscard]] const auto& getNotTags() const { return notTags; }
	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] const auto& getNotCultures() const { return notCultures; }
	[[nodiscard]] const auto& getDiscrimination() const { return discrimination; }

	// elements are EU5::Country::getGovernmentElements(): government type, laws, policies, reforms, privileges and value leanings.
	[[nodiscard]] double getScore(const std::string& government, const std::set<std::string>& elements) const;

  private:
	void registerKeys();

	std::set<std::string> governments;
	std::set<std::string> requiredGovernments; // the only EU5 governments the law is for, whatever else votes for it
	std::set<std::string> policies;				 // EU5 laws or policies, either will do.
	std::set<std::string> reforms;
	std::set<std::string> privileges;
	std::set<std::string> values; // societal value leanings: serfdom, free_subjects...
	bool oldWorldOnly = false;		// the game hides the law from colonies and new world countries.
	// What the game's is_visible and can_enact ask for, so we don't hand out laws Vic3 swaps out at game start.
	bool frontierOnly = false;			  // frontier colonization wants a decentralized neighbour.
	std::set<std::string> religions;	  // Vic3 state religions the law is for: people of the book is for Muslims.
	std::set<std::string> tags;		  // countries the law is for: manorialism is Austria's serfdom.
	std::set<std::string> notTags;	  // countries that get a variant instead.
	std::set<std::string> cultures;	  // primary cultures the law is for: warrior caste is the Japanese peasant levies.
	std::set<std::string> notCultures; // primary cultures that get a variant instead.
	std::string discrimination;		  // how a citizenship law treats other cultures: ethnostate, national_supremacy...
};
} // namespace mappers

#endif // LAW_MAPPING_H
