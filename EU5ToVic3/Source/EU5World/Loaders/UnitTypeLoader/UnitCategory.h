#ifndef EU5_UNIT_CATEGORY_H
#define EU5_UNIT_CATEGORY_H
#include "Parser.h"

/* A regiment or ship category in in_game/common/unit_categories. All we want is whether it fights on land or at sea:
 *		army_light_infantry = { is_army = yes ... }
 *		navy_heavy_ship = { is_army = no ... }
 * Every vanilla category says it. One that doesn't counts as an army category.
 */

namespace EU5
{
class UnitCategory: commonItems::parser
{
  public:
	explicit UnitCategory(std::istream& theStream);

	[[nodiscard]] auto isNaval() const { return naval; }

  private:
	void registerKeys();

	bool naval = false;
};
} // namespace EU5

#endif // EU5_UNIT_CATEGORY_H
