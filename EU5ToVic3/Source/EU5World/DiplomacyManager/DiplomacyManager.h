#ifndef EU5_DIPLOMACY_MANAGER_H
#define EU5_DIPLOMACY_MANAGER_H
#include "Date.h"
#include "EU5Agreement.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <set>

/* diplomacy_manager holds two kinds of things. Keyed by country ID are per-country diplomatic states (diplomats, relations with
 * everyone and their mother, and rivals_2={ list={ { country=1141 date=1337.4.1 } } }). Unkeyed are the pacts themselves (see
 * Agreement). We grab rivals, pacts and truces, and leave the opinions be.
 *
 * Truces: a 1337 start save has none, but the game knows truce/truce_days, and relations={ ID={ last_war=1337.4.1 war_score=9 } } is
 * there already. We expect the truce where EU4 had it: in the relation with the target, next to last_war and war_score.
 * If truce= carries a date, that's when it ends. If it doesn't, we work the end out the way the game does: TRUCE_YEARS (5) plus
 * SCALED_TRUCE_YEARS (10) times the war score, from the date of the last war.
 *
 * Personal unions are not pacts in EU5, but international organizations. importUnions() files them here as agreements of class "union",
 * senior partner first, so that the Vic3 side sees all overlord-subject business in one place.
 */

namespace EU5
{
class CountryManager;
class InternationalOrganizationManager;
class DiplomacyManager: commonItems::parser
{
  public:
	DiplomacyManager() = default;

	void loadDiplomacy(std::istream& theStream);
	void linkCountries(const CountryManager& countryManager);
	void importUnions(const InternationalOrganizationManager& organizationManager);
	// A country took another tag. Its pacts carry on under the new one.
	void retagCountry(const std::string& oldTag, const std::string& newTag);

	[[nodiscard]] const auto& getAgreements() const { return agreements; }
	[[nodiscard]] const auto& getRivalIDs() const { return rivalIDs; }
	[[nodiscard]] const auto& getRivals() const { return rivals; }
	[[nodiscard]] const auto& getTruceIDs() const { return truceIDs; }
	[[nodiscard]] const auto& getTruces() const { return truces; }

  private:
	void registerKeys();
	void storeTruce(int targetID);
	// linkCountries in parts. Each turns IDs into tags, returns how many it linked and warns once about the broken ones.
	int linkAgreements(const CountryManager& countryManager);
	int linkRivals(const CountryManager& countryManager);
	int linkTruces(const CountryManager& countryManager);

	parser countryParser;
	parser rivalsParser;
	parser rivalParser;
	parser relationsParser;
	parser relationParser;

	// scratch for the country and relation being parsed
	int currentCountryID = 0;
	bool currentTruce = false;
	std::optional<date> currentTruceEnd;
	std::optional<date> currentLastWar;
	double currentWarScore = 0;

	std::vector<Agreement> agreements;
	std::map<int, std::set<int>> rivalIDs;			// country ID, its rivals' IDs
	std::map<int, std::map<int, date>> truceIDs; // country ID, truce target ID -> truce end

	std::map<std::string, std::set<std::string>> rivals;		  // linked: tag, its rivals' tags
	std::map<std::string, std::map<std::string, date>> truces; // linked: tag, truce target tag -> truce end
};
} // namespace EU5

#endif // EU5_DIPLOMACY_MANAGER_H
