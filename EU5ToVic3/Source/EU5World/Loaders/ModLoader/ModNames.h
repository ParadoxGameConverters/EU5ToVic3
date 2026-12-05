#ifndef EU5_MODNAMES_H
#define EU5_MODNAMES_H
#include "Parser.h"
#include <string>
#include <utility>
#include <vector>

/* EU5 saves list the mods they were played with in the metadata:
 *
 * playthrough_playset_info={
 *		latest_mods_used={
 *			"Better Road Builder"="1.6"
 *			"Brandenburg Country Pack"="1.1"
 *		}
 *		history_mods_used={ { ... } { ... } }
 *	}
 *
 * The keys are the names from each mod's .metadata/metadata.json, values its version. A mod that's no longer on disk when the save is written
 * is recorded by its path instead ("C:/.../workshop/content/3450310/3600623918/"="0.0.0").
 */

namespace EU5
{
class ModNames: commonItems::parser
{
  public:
	explicit ModNames(std::istream& theStream);

	[[nodiscard]] const auto& getUsedMods() const { return usedMods; } // name, version, in load order

  private:
	void registerKeys();

	parser modsParser;

	std::vector<std::pair<std::string, std::string>> usedMods;
};
} // namespace EU5

#endif // EU5_MODNAMES_H
