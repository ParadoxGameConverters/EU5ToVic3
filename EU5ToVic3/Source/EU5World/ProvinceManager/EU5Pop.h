#ifndef EU5_POP_H
#define EU5_POP_H
#include "Parser.h"

/* EU5 keeps actual pops per location. Each pop carries a type (nobles, clergy, burghers, peasants, slaves, tribesmen...), a culture,
 * a religion and a size. Size is fractional in EU5 (1.0 being a thousand people) and we keep it as such until we're done splitting
 * locations across states.
 *
 * NOTE: Save layout is PROVISIONAL. We have no EU5 save at hand, so this parser reads the minimal set of keys we expect to find
 * in a pop block (type, culture, religion, size). Where pops actually live in the save (inside locations or in a separate pop
 * database referenced by ID) is still unknown, so Location doesn't parse pops itself - the linker shoves them in via addPop().
 */

namespace EU5
{
class Pop: commonItems::parser
{
  public:
	Pop() = default;
	explicit Pop(std::istream& theStream);
	Pop(std::string theType, std::string theCulture, std::string theReligion, double theSize);

	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] auto getSize() const { return size; }

	void setCulture(const std::string& theCulture) { culture = theCulture; }
	void setReligion(const std::string& theReligion) { religion = theReligion; }
	void setSize(const double theSize) { size = theSize; }

  private:
	void registerKeys();

	std::string type;
	std::string culture;
	std::string religion;
	double size = 0.0;
};
} // namespace EU5

#endif // EU5_POP_H
