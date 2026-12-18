#ifndef DIPLOMATIC_PLAY_H
#define DIPLOMATIC_PLAY_H
#include <string>
#include <vector>

/* A war under way at game start: a Vic3 1.15 diplomatic play (common/history/diplomatic_plays) that has gone to war.
 *		c:SPC ?= { create_diplomatic_play = { target_state = c:SPA.capital war = yes type = dp_revolution } }
 * Plays over a state (dp_conquer_state, dp_return_state) go for the target's capital, the rest name the target country. Civil wars are
 * dp_revolution with annex_as_civil_war = yes, over the target's capital, as vanilla's Carlist war has them. Backers join
 * through random_diplomatic_play with add_initiator_backers and add_target_backers, picking the play by its initiator and target, as a
 * country may be in more than one. We give plays no name, as vanilla's Fezzan revolt
 * has none either.
 */

namespace V3
{
struct DiplomaticPlay
{
	std::string initiator;
	std::string target;
	std::string type;
	std::vector<std::string> initiatorBackers;
	std::vector<std::string> targetBackers;

	[[nodiscard]] bool isRevolution() const { return type == "dp_revolution"; }
	[[nodiscard]] bool isOverState() const { return type == "dp_conquer_state" || type == "dp_return_state" || isRevolution(); }
	bool operator==(const DiplomaticPlay&) const = default;
};
} // namespace V3

#endif // DIPLOMATIC_PLAY_H
