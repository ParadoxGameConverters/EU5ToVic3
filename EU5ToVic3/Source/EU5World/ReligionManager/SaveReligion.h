#ifndef EU5_SAVE_RELIGION_H
#define EU5_SAVE_RELIGION_H
#include "Color.h"
#include "Parser.h"

/* A religion as the save knows it, in religion_manager={ database={ 12={ name=catholic key=catholic definition=catholic group=christian
 * ... } } }. Pops, locations, characters and countries all refer to religions by this ID. As with cultures, one that stems from nothing
 * the installation knows comes from a missing mod, and we flag it.
 */

namespace EU5
{
class SaveReligion: commonItems::parser
{
  public:
	SaveReligion() = default;
	SaveReligion(std::istream& theStream, int theID);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] auto getID() const { return religionID; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getDefinition() const { return definition; }
	[[nodiscard]] const auto& getGroup() const { return group; }
	[[nodiscard]] const auto& getLanguage() const { return language; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] auto isFromMissingMod() const { return fromMissingMod; }

	void setFromMissingMod() { fromMissingMod = true; }

  private:
	void registerKeys();

	int religionID = 0;
	std::string name;
	std::string definition; // the common/religions entry this one stems from.
	std::string group;
	std::string language; // liturgical
	std::optional<commonItems::Color> color;
	bool fromMissingMod = false;
};
} // namespace EU5

#endif // EU5_SAVE_RELIGION_H
