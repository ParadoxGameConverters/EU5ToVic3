#ifndef EU5_COAT_OF_ARMS_LOADER_H
#define EU5_COAT_OF_ARMS_LOADER_H
#include "CoatOfArms.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <filesystem>
#include <map>
#include <memory>

/* EU5's coats of arms come from two places:
 *  - the installation and mods: the .txt files in main_menu/common/coat_of_arms/coat_of_arms (countries, subs, dynasties, random templates), keyed by
 *    name. The textures they draw with (main_menu/gfx/coat_of_arms/...) aren't loaded here: FlagCrafter looks up the ones our coats need.
 *  - the save, for coats the game made up on the spot (create_country_coa and friends). The token table knows coat_of_arms_manager with a
 *    name map and a database, same as CK3's, so that's what we read. The 1337 observer save has none, so this is unverified until a save
 *    with a dynamic coat shows up. A save-made coat overrides an installation one of the same name.
 * Mods may drop any of this into in_game/ just as well, so we look there too.
 */

namespace EU5
{
class CoatOfArmsLoader: commonItems::parser
{
  public:
	CoatOfArmsLoader() = default;

	void loadCoatsOfArms(const commonItems::ModFilesystem& modFS);
	void loadCoatsOfArms(std::istream& theStream);
	void loadDynamicCoatsOfArms(std::istream& theStream);

	[[nodiscard]] const auto& getCoatsOfArms() const { return coatsOfArms; }
	[[nodiscard]] std::shared_ptr<CoatOfArms> getCoatOfArms(const std::string& key) const;

  private:
	void registerKeys();
	void registerDynamicKeys();

	parser databaseParser;
	parser nameMapParser;

	std::map<std::string, std::shared_ptr<CoatOfArms>> coatsOfArms;

	std::map<long long, std::shared_ptr<CoatOfArms>> dynamicCoatsOfArms; // save's coat_of_arms_manager_database
	std::map<std::string, long long> dynamicNames;								// save's coat_of_arms_manager_name_map
};
} // namespace EU5

#endif // EU5_COAT_OF_ARMS_LOADER_H
