#ifndef EU5_FLAG_DEFINITION_H
#define EU5_FLAG_DEFINITION_H
#include "Date.h"
#include "Parser.h"
#include <set>

/* One flag_definition out of an EU5 flag definition list:
 *
 *		flag_definition = {
 *			coa = SWE_cross
 *			priority = 50
 *			trigger = { coa_def_reformation_age_4_trigger = yes }
 *		}
 *
 * The game picks the valid definition with the highest priority. We can't run EU5 script, but the bulk of what these triggers ask is the
 * age, the date, the government, the rank and the revolutionary_republic reform, which we know. So a trigger counts as valid only if all
 * it holds is a flat list of the coa_def_ scripted triggers we understand (see isValidFor), each with yes or no. Anything else (ownership
 * of some location, dynasties, OR blocks...) and we say no, which leaves the country with its plainer flag. Better plain than wrong.
 */

namespace EU5
{
struct CoAContext
{
	int age = 1; // 1 (traditions) to 6 (revolutions)
	date currentDate = date("1337.4.1");
	std::string governmentType;	 // monarchy, republic, theocracy, tribe, steppe_horde
	std::string countryRank;		 // rank_county, rank_duchy, rank_kingdom, rank_empire
	std::set<std::string> reforms; // revolutionary_republic, privy_council...
};

class FlagDefinition: commonItems::parser
{
  public:
	FlagDefinition() = default;
	explicit FlagDefinition(std::istream& theStream);

	[[nodiscard]] const auto& getCoA() const { return coa; }
	[[nodiscard]] auto getPriority() const { return priority; }
	[[nodiscard]] bool isValidFor(const CoAContext& context) const;

  private:
	void registerKeys();
	[[nodiscard]] static std::optional<bool> evaluateCondition(const std::string& condition, const CoAContext& context);

	parser triggerParser;

	std::string coa; // Empty if it's a template list (coa = list "..."), which we can't use.
	int priority = 0;
	std::vector<std::pair<std::string, bool>> conditions; // coa_def_reformation_age_4_trigger -> yes
	bool understood = true;											// false if the trigger holds anything besides conditions we know.
};
} // namespace EU5

#endif // EU5_FLAG_DEFINITION_H
