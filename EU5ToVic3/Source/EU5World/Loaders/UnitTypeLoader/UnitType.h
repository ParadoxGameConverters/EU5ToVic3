#ifndef EU5_UNIT_TYPE_H
#define EU5_UNIT_TYPE_H
#include "Parser.h"

/* A regiment or ship type in in_game/common/unit_types. Nearly all are copies of another type and leave the category to it:
 *		a_light_infantry = { category = army_light_infantry ... }
 *		a_hunters = { copy_from = a_age_5_absolutism_light_infantry ... }
 */

namespace EU5
{
class UnitType: commonItems::parser
{
  public:
	explicit UnitType(std::istream& theStream);

	[[nodiscard]] const auto& getCategory() const { return category; }
	[[nodiscard]] const auto& getCopyFrom() const { return copyFrom; }

  private:
	void registerKeys();

	std::string category;
	std::string copyFrom;
};
} // namespace EU5

#endif // EU5_UNIT_TYPE_H
