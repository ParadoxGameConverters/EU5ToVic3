#ifndef EU5_UNIT_TYPE_LOADER_H
#define EU5_UNIT_TYPE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>

/* in_game/common/unit_types: 400-odd regiment and ship types, nearly all copied from age templates (a_hunters copies
 * a_age_5_absolutism_light_infantry, which copies a_light_infantry, which has the category). We only want the category:
 * army_light_infantry, army_heavy_cavalry, navy_heavy_ship and such. Whether a category is naval comes from
 * in_game/common/unit_categories, not from its name, so a mod's ships count as ships whatever it calls them.
 */

namespace EU5
{
class UnitTypeLoader: commonItems::parser
{
  public:
	UnitTypeLoader() = default;

	void loadUnitTypes(const commonItems::ModFilesystem& modFS);

	// These are for testing.
	void loadUnitTypes(std::istream& theStream);
	void loadUnitCategories(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getCategory(const std::string& unitType) const;
	[[nodiscard]] bool isNavalCategory(const std::string& category) const;
	[[nodiscard]] auto getUnitTypeCount() const { return copiedFrom.size(); }

  private:
	void registerKeys();
	void resolveCategories();

	parser unitCategoriesParser;

	std::map<std::string, bool> navalByCategory;
	std::map<std::string, std::string> ownCategories; // only those that say it themselves
	std::map<std::string, std::string> copiedFrom;
	std::map<std::string, std::string> categories; // every type that has one, its own or copied
};
} // namespace EU5

#endif // EU5_UNIT_TYPE_LOADER_H
