#ifndef EU5_UNIT_TYPE_LOADER_H
#define EU5_UNIT_TYPE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>

/* in_game/common/unit_types: 400-odd regiment and ship types, nearly all copied from age templates (a_hunters copies
 * a_age_5_absolutism_light_infantry, which copies a_light_infantry, which has the category). We only want the category:
 * army_light_infantry, army_heavy_cavalry, navy_heavy_ship and such.
 */

namespace EU5
{
class UnitTypeLoader: commonItems::parser
{
  public:
	UnitTypeLoader() = default;

	void loadUnitTypes(const commonItems::ModFilesystem& modFS);
	void loadUnitTypes(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getCategory(const std::string& unitType) const;
	[[nodiscard]] auto getUnitTypeCount() const { return copiedFrom.size(); }

  private:
	void registerKeys();
	void resolveCategories();

	std::map<std::string, std::string> ownCategories; // only those that say it themselves
	std::map<std::string, std::string> copiedFrom;
	std::map<std::string, std::string> categories; // every type that has one, its own or copied
};
} // namespace EU5

#endif // EU5_UNIT_TYPE_LOADER_H
