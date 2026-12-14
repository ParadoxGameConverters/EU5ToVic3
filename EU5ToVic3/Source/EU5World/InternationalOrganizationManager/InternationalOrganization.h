#ifndef EU5_INTERNATIONAL_ORGANIZATION_H
#define EU5_INTERNATIONAL_ORGANIZATION_H
#include "Date.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* An international organization, from international_organization_manager={ database={ 0={ ... } } }. EU5 throws a lot of things in here:
 *		type=hre					leader=2161 (the emperor), all_members, countries_with_special_status_v2={ emperor={} elector={} ... },
 *									implemented_laws={ imperial_voting_law={ object=erbkaisertum_policy } ... }
 *		type=union				personal unions. No leader= at all: a union is led by a character (the shared ruler), not a country.
 *		type=marriage_union	two crowns joined by marriage, also led by characters (both spouses).
 *		type=middle_kingdom	the Celestial Empire, leader = whoever holds the mandate.
 * and catholic_church, sect, autocephalous_patriarchate, hindu_branch, shinto, high_kingship, lordship_of_ireland, japanese_shogunate,
 * guelphs_io, ghibellines_io, ilkhanate, tatar_yoke, swiss_confederation, tribal_confederation, jurchen_confederation... which we parse
 * just the same and mostly ignore.
 *
 * Countries are IDs, as everywhere in the save. The linker files the tags.
 */

namespace EU5
{
class InternationalOrganization: commonItems::parser
{
  public:
	InternationalOrganization() = default;
	InternationalOrganization(std::istream& theStream, int theID);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] auto getID() const { return organizationID; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getLeaderID() const { return leaderID; }
	[[nodiscard]] const auto& getMemberIDs() const { return memberIDs; }
	[[nodiscard]] const auto& getSpecialStatusIDs() const { return specialStatusIDs; } // status -> country IDs
	[[nodiscard]] const auto& getLaws() const { return laws; }								  // law -> implemented policy
	[[nodiscard]] const auto& getCreationDate() const { return creationDate; }
	[[nodiscard]] bool hasPolicy(const std::string& policy) const;

	// linked data
	[[nodiscard]] const auto& getLeader() const { return leader; }
	[[nodiscard]] const auto& getMembers() const { return members; }
	[[nodiscard]] const auto& getSpecialStatuses() const { return specialStatuses; } // status -> tags
	[[nodiscard]] std::set<std::string> getCountriesWithStatus(const std::string& status) const;

	void setLeader(const std::string& theLeader) { leader = theLeader; }
	void setMembers(const std::set<std::string>& theMembers) { members = theMembers; }
	void setSpecialStatuses(const std::map<std::string, std::set<std::string>>& theStatuses) { specialStatuses = theStatuses; }

  private:
	void registerKeys();

	parser statusParser;
	parser lawsParser;

	int organizationID = 0;
	std::string type;
	std::optional<int> leaderID;
	std::vector<int> memberIDs;
	std::map<std::string, std::vector<int>> specialStatusIDs;
	std::map<std::string, std::string> laws;
	date creationDate;

	std::string leader;
	std::set<std::string> members;
	std::map<std::string, std::set<std::string>> specialStatuses;
};
} // namespace EU5

#endif // EU5_INTERNATIONAL_ORGANIZATION_H
