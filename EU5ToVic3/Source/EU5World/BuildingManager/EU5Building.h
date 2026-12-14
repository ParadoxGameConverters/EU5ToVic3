#ifndef EU5_BUILDING_H
#define EU5_BUILDING_H
#include "Parser.h"
#include <optional>

/* A building in building_manager={ database={ 0={ type=brewery level=1 location=1 owner=3 ... } } }. Location and owner are IDs. */

namespace EU5
{
class Building: commonItems::parser
{
  public:
	Building() = default;
	Building(std::istream& theStream, long long theID);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] auto getID() const { return buildingID; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] auto getLevel() const { return level; }
	[[nodiscard]] const auto& getLocationID() const { return locationID; }
	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }

  private:
	void registerKeys();

	long long buildingID = 0;
	std::string type;
	int level = 1;
	std::optional<int> locationID;
	std::optional<int> ownerID; // a country
};
} // namespace EU5

#endif // EU5_BUILDING_H
