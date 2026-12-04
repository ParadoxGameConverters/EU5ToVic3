#ifndef EU5_BUILDING_MANAGER_H
#define EU5_BUILDING_MANAGER_H
#include "EU5Building.h"
#include "Parser.h"
#include <map>

namespace EU5
{
class BuildingManager: commonItems::parser
{
  public:
	BuildingManager() = default;

	void loadBuildings(std::istream& theStream);

	[[nodiscard]] const auto& getBuildings() const { return buildings; }

  private:
	void registerKeys();

	parser databaseParser;

	std::map<long long, std::shared_ptr<Building>> buildings; // Same generational IDs as pops.
};
} // namespace EU5

#endif // EU5_BUILDING_MANAGER_H
