#ifndef EU5_POP_H
#define EU5_POP_H
#include "Parser.h"

/* EU5 keeps actual pops. Each pop carries a type (nobles, clergy, burghers, laborers, soldiers, peasants, tribesmen, slaves), an estate,
 * a culture, a religion and a size. Size is fractional and counted in thousands (17.13552 is 17,135 people; Sweden's pops at 1337 add
 * up to ~625, its recorded population being 624.72) and we keep it as such until we're done splitting locations across states.
 *
 * Pops live in their own database in the save (population={ database={ 0={...} 1={...} } }), and locations refer to them by ID
 * (location population={ pops={ 0 1 2 } }). Culture and religion are save IDs into culture_manager and religion_manager, so we keep
 * the IDs as parsed and have the linker file the actual names later. Should a save (or a test) give us names directly, we take those.
 */

namespace EU5
{
class Pop: commonItems::parser
{
  public:
	Pop() = default;
	explicit Pop(std::istream& theStream);
	Pop(std::string theType, std::string theCulture, std::string theReligion, double theSize);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getEstate() const { return estate; }
	[[nodiscard]] const auto& getStatus() const { return status; } // Primary, Accepted, Tolerated or nothing at all.
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] const auto& getCultureID() const { return cultureID; }
	[[nodiscard]] const auto& getReligionID() const { return religionID; }
	[[nodiscard]] auto getSize() const { return size; }
	[[nodiscard]] auto getLiteracy() const { return literacy; }

	void setCulture(const std::string& theCulture) { culture = theCulture; }
	void setReligion(const std::string& theReligion) { religion = theReligion; }
	void setSize(const double theSize) { size = theSize; }

  private:
	void registerKeys();

	std::string type;
	std::string estate;
	std::string status;
	std::string culture;
	std::string religion;
	std::optional<int> cultureID;	 // ID 0 is a perfectly valid culture (dakelh), so no ID is no ID.
	std::optional<int> religionID; // Same.
	double size = 0.0;
	double literacy = 0.0;
};
} // namespace EU5

#endif // EU5_POP_H
