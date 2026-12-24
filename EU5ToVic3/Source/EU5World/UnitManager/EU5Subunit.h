#ifndef EU5_SUBUNIT_H
#define EU5_SUBUNIT_H
#include "Parser.h"
#include <optional>

/* A regiment or a ship in subunit_manager={ database={ 123={ owner=3 home=15806 type=a_musketeers strength=2.37 levies={...} ... } } }.
 * Owner is a country ID, home a location ID. Levies carry a levies block.
 * Strength is that of a regiment, and how much a full one has depends on its type: 0.2 for a_mailed_knights, 3 for a_grenadiers. Saves
 * leave it out when it's 1.
 */

namespace EU5
{
class Subunit: commonItems::parser
{
  public:
	Subunit() = default;
	explicit Subunit(std::istream& theStream);

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?

	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }
	[[nodiscard]] const auto& getHomeID() const { return homeID; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] auto isLevy() const { return levy; }
	[[nodiscard]] auto getStrength() const { return strength; }

  private:
	void registerKeys();

	std::optional<int> ownerID;
	std::optional<int> homeID;
	std::string type;
	bool levy = false;
	double strength = 1.0;
};
} // namespace EU5

#endif // EU5_SUBUNIT_H
