#ifndef EU5_SAVE_CULTURE_H
#define EU5_SAVE_CULTURE_H
#include "Color.h"
#include "Parser.h"

/* A culture as the save knows it, in culture_manager={ database={ 1851={ name=swedish culture_definition=swedish ... } } }.
 * Everything in the save refers to cultures by this ID. Most mirror common/cultures one to one (name and culture_definition match).
 * Runtime ones need not. When a whole culture group merges, the new culture is named after the group, and one of its members
 * serves as its backbone, a definition the installation knows:
 *   2087={ name="italian_group" key="italian_group_merge" culture_definition=acciaioli_bank_culture language=tuscan_dialect
 *          merged_culture_group=italian_group ... }
 * Ones from mods that were removed mid-game stem from nothing we know; we flag those as coming from a missing mod.
 */

namespace EU5
{
class SaveCulture: commonItems::parser
{
  public:
	SaveCulture() = default;
	SaveCulture(std::istream& theStream, int theID);

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?

	[[nodiscard]] auto getID() const { return cultureID; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getDefinition() const { return definition; }
	[[nodiscard]] const auto& getLanguage() const { return language; }
	[[nodiscard]] const auto& getMergedCultureGroup() const { return mergedCultureGroup; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] auto getSize() const { return size; }
	[[nodiscard]] auto isFromMissingMod() const { return fromMissingMod; }

	void setFromMissingMod() { fromMissingMod = true; }

  private:
	void registerKeys();

	int cultureID = 0;
	std::string name;
	std::string definition;			  // culture_definition, the common/cultures entry this one stems from.
	std::string language;			  // a language or a dialect
	std::string mergedCultureGroup; // set when a whole culture group merged into this one, as Italians and Germans do late in the game.
	std::optional<commonItems::Color> color;
	double size = 0; // thousands of people, as with pops.
	bool fromMissingMod = false;
};
} // namespace EU5

#endif // EU5_SAVE_CULTURE_H
