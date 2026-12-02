#ifndef EU5_DIPLOMACY_MANAGER_H
#define EU5_DIPLOMACY_MANAGER_H
#include "EU5Agreement.h"
#include "Parser.h"
#include <map>
#include <set>

/* diplomacy_manager holds two kinds of things. Keyed by country ID are per-country diplomatic states (diplomats, relations with
 * everyone and their mother, and rivals_2={ list={ { country=1141 date=1337.4.1 } } }). Unkeyed are the pacts themselves (see
 * Agreement). We grab rivals and pacts, and leave the opinions be.
 *
 * TODO: EU5 - truces. A 1337 start save has none, and we haven't seen where they live yet.
 */

namespace EU5
{
class CountryManager;
class DiplomacyManager: commonItems::parser
{
  public:
	DiplomacyManager() = default;

	void loadDiplomacy(std::istream& theStream);
	void linkCountries(const CountryManager& countryManager);

	[[nodiscard]] const auto& getAgreements() const { return agreements; }
	[[nodiscard]] const auto& getRivalIDs() const { return rivalIDs; }
	[[nodiscard]] const auto& getRivals() const { return rivals; }

  private:
	void registerKeys();

	std::vector<Agreement> agreements;
	std::map<int, std::set<int>> rivalIDs; // country ID, its rivals' IDs

	std::map<std::string, std::set<std::string>> rivals; // linked: tag, its rivals' tags
};
} // namespace EU5

#endif // EU5_DIPLOMACY_MANAGER_H
