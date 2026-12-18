#ifndef EU5_WAR_H
#define EU5_WAR_H
#include "Date.h"
#include "Parser.h"
#include <optional>

/* A war in war_manager={ database={ 1={ ... } } }:
 *		all={ { country=234 all_history={ { request={ side=Attacker ... } joined={...} } } status=Active } ... }
 *		original_attacker=234 original_attacker_target=245 original_defenders={ 245 }
 *		take_province={ type=crusade_conquest casus_belli=cb_crusade target={...} }
 *		war_name={ name=CRUSADE_WAR_NAME ordinal=1 bases={ Second=LIT } }	(or just war_name=SCALIGER_WAR_NAME)
 *		start_date=1283.1.1
 *		revolt=yes		(civil wars, which have no casus belli)
 * Countries are IDs. We keep the sides (attackers and defenders, primaries first), the casus belli and whether it's a revolt, which is all
 * Vic3 can use.
 */

namespace EU5
{
class War: commonItems::parser
{
  public:
	War() = default;
	War(std::istream& theStream, long long theID);

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?

	[[nodiscard]] auto getID() const { return warID; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getCasusBelli() const { return casusBelli; }
	[[nodiscard]] auto isRevolt() const { return revolt; }
	[[nodiscard]] const auto& getStartDate() const { return startDate; }
	[[nodiscard]] const auto& getAttackerIDs() const { return attackerIDs; } // order matters! first is primary attacker.
	[[nodiscard]] const auto& getDefenderIDs() const { return defenderIDs; } // order matters! first is primary defender.

	// linked data
	[[nodiscard]] const auto& getAttackers() const { return attackers; }
	[[nodiscard]] const auto& getDefenders() const { return defenders; }

	void setAttackers(const std::vector<std::string>& theAttackers) { attackers = theAttackers; }
	void setDefenders(const std::vector<std::string>& theDefenders) { defenders = theDefenders; }

  private:
	void registerKeys();
	void parseParticipant(std::istream& theStream);
	void clearAllRegisteredKeywords();
	static void enlist(std::vector<int>& theSide, int countryID, bool primary);

	parser nameParser;
	parser goalParser;

	long long warID = 0; // generational: EU5 counts up in the high bits, well past int.
	std::string name;
	std::string casusBelli;
	bool revolt = false;
	date startDate;
	std::optional<int> originalAttacker;
	std::optional<int> originalDefender;
	std::vector<int> attackerIDs;
	std::vector<int> defenderIDs;

	std::vector<std::string> attackers;
	std::vector<std::string> defenders;
};
} // namespace EU5

#endif // EU5_WAR_H
