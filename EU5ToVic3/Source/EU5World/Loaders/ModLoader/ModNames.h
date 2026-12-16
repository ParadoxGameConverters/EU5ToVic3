#ifndef EU5_MODNAMES_H
#define EU5_MODNAMES_H
#include "Parser.h"
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

/* A save's metadata lists the mods it was played with, as name = version, in load order:
 *		playthrough_playset_info={
 *			latest_mods_used={
 *				"Better Road Builder"="1.6"
 *				"Brandenburg Country Pack"="1.1"
 *			}
 *			history_mods_used={ { ... } { ... } }
 *		}
 * latest_mods_used is what we load. history_mods_used holds the earlier lists, each like latest_mods_used. Of those we keep only the
 * mods that aren't used anymore, to log them for debugging: a mod dropped mid-game may have brought definitions the save still points to.
 * The names are those in each mod's .metadata/metadata.json. A mod that wasn't on disk when the save was written goes by its path
 * instead, with version 0.0.0:
 *				"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/"="0.0.0"
 */

namespace EU5
{
class ModNames: commonItems::parser
{
  public:
	explicit ModNames(std::istream& theStream);

	[[nodiscard]] const auto& getUsedMods() const { return usedMods; }		 // name, version, in load order
	[[nodiscard]] const auto& getDroppedMods() const { return droppedMods; } // used earlier in the game, not anymore

  private:
	void registerKeys();
	[[nodiscard]] static std::vector<std::pair<std::string, std::string>> parseModList(std::istream& theStream);

	std::vector<std::pair<std::string, std::string>> usedMods;
	std::map<std::string, std::set<std::string>> droppedMods; // name -> versions it had
};
} // namespace EU5

#endif // EU5_MODNAMES_H
