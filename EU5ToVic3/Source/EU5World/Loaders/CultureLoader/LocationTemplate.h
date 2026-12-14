#ifndef EU5_LOCATION_TEMPLATE_H
#define EU5_LOCATION_TEMPLATE_H
#include "Parser.h"

/* A location as in_game/map_data/location_templates.txt sets it up at game start:
 *		stockholm = { topography = flatland vegetation = grasslands climate = continental religion = catholic culture = swedish ... }
 * We're after the culture. Lakes, seas and wastelands have nobody and so no culture either.
 */

namespace EU5
{
class LocationTemplate: commonItems::parser
{
  public:
	explicit LocationTemplate(std::istream& theStream);

	[[nodiscard]] const auto& getCulture() const { return culture; }

  private:
	void registerKeys();

	std::string culture;
};
} // namespace EU5

#endif // EU5_LOCATION_TEMPLATE_H
