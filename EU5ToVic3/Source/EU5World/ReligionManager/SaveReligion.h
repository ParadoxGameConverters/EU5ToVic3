#ifndef EU5_SAVE_RELIGION_H
#define EU5_SAVE_RELIGION_H
#include "Color.h"
#include "Parser.h"

/* One entry of the save's religion database, stored under its ID:
 *   religion_manager={ database={ 12={ name="catholic" ... definition=catholic color=rgb { 178 127 0 } group=christian ... } } }
 * Pops, locations, characters and countries give their religion only as this ID, so this is where we learn its name.
 * definition is the common/religions entry the religion is built on. In the 1826 save all 293 religions are named after it.
 * If the installation knows neither the name nor the definition, the religion comes from a mod that is missing, and
 * ReligionManager flags it. Group and color matter only for those: ReligionLoader builds them from what the save says.
 */

namespace EU5
{
class SaveReligion: commonItems::parser
{
  public:
	SaveReligion() = default;
	SaveReligion(std::istream& theStream, int theID);

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?

	[[nodiscard]] auto getID() const { return religionID; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getDefinition() const { return definition; }
	[[nodiscard]] const auto& getGroup() const { return group; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] auto isFromMissingMod() const { return fromMissingMod; }

	void setFromMissingMod() { fromMissingMod = true; }

  private:
	void registerKeys();

	int religionID = 0;
	std::string name;
	std::string definition; // the common/religions entry this one stems from.
	std::string group;
	std::optional<commonItems::Color> color;
	bool fromMissingMod = false;
};
} // namespace EU5

#endif // EU5_SAVE_RELIGION_H
