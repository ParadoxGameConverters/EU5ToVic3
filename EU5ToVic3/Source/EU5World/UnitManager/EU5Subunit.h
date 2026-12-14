#ifndef EU5_SUBUNIT_H
#define EU5_SUBUNIT_H
#include "Parser.h"
#include <optional>

/* A regiment or a ship in subunit_manager={ database={ 123={ owner=3 home=15806 type=a_musketeers levies={...} ... } } }.
 * Owner is a country ID, home a location ID. Levies carry a levies block, hired companies a mercenary ID.
 */

namespace EU5
{
class Subunit: commonItems::parser
{
  public:
	Subunit() = default;
	explicit Subunit(std::istream& theStream);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?

	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }
	[[nodiscard]] const auto& getHomeID() const { return homeID; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] auto isLevy() const { return levy; }
	[[nodiscard]] auto isMercenary() const { return mercenary; }
	[[nodiscard]] auto isShip() const { return type.starts_with("n_"); }

  private:
	void registerKeys();

	std::optional<int> ownerID;
	std::optional<int> homeID;
	std::string type;
	bool levy = false;
	bool mercenary = false;
};
} // namespace EU5

#endif // EU5_SUBUNIT_H
