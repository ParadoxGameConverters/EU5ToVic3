#ifndef LAND_SETTLER_H
#define LAND_SETTLER_H
#include <memory>
#include <utility>
#include <vector>

namespace V3
{
class SubState;

/* EU5 people live where EU5 put them, and Vic3 land there may not feed them. Whoever finds no land to work ends up a jobless laborer who,
 * unlike a peasant, buys all of their food, and that starves the whole market. So those too many for a substate move to other substates of
 * the same country that have land to spare: incorporated ones first, each getting people in proportion to its free land.
 */
class LandSettler
{
  public:
	struct Settlement
	{
		double moved = 0;
		double landless = 0; // nowhere in the country to go.
	};

	// Substates of one country, each with the number of people its land can employ and feed. Slaves stay where they are.
	static Settlement settle(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities);
	[[nodiscard]] static double countLandless(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities);

  private:
	static double settleInto(const std::vector<std::pair<std::shared_ptr<SubState>, double>>& landCapacities, bool incorporated);
};
} // namespace V3
#endif // LAND_SETTLER_H
