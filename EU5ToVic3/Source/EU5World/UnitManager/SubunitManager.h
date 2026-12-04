#ifndef EU5_SUBUNIT_MANAGER_H
#define EU5_SUBUNIT_MANAGER_H
#include "EU5Subunit.h"
#include "Parser.h"
#include <map>

/* subunit_manager is every regiment and ship in the world. Units (armies, fleets) only group them, and we regroup them anyway,
 * so we don't bother with unit_manager.
 */

namespace EU5
{
class SubunitManager: commonItems::parser
{
  public:
	SubunitManager() = default;

	void loadSubunits(std::istream& theStream);

	[[nodiscard]] const auto& getSubunits() const { return subunits; }

  private:
	void registerKeys();

	parser databaseParser;

	std::map<long long, std::shared_ptr<Subunit>> subunits;
};
} // namespace EU5

#endif // EU5_SUBUNIT_MANAGER_H
