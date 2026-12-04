#ifndef V3_FLAG_NAME_LOADER_H
#define V3_FLAG_NAME_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <set>

/* Same as EU4ToVic3's: we only want the names of whatever's defined at the top of a folder - coats of arms or flag definition lists.
 * Both are littered with @variables, which we resolve first so @[ 333 / 768 ] doesn't masquerade as a coat named "333".
 */

namespace V3
{
class FlagNameLoader: commonItems::parser
{
  public:
	FlagNameLoader() = default;
	void loadKnownFlags(const commonItems::ModFilesystem& modFS, const std::string& folder);
	void loadKnownFlags(std::istream& theStream);

	[[nodiscard]] const auto& getKnownFlags() const { return knownFlags; }

  private:
	void registerKeys();

	std::set<std::string> knownFlags;
};
} // namespace V3

#endif // V3_FLAG_NAME_LOADER_H
