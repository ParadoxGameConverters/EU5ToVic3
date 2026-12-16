#ifndef EU5_COAT_OF_ARMS_H
#define EU5_COAT_OF_ARMS_H
#include "Emblem.h"
#include "EmblemInstance.h"
#include "Parser.h"
#include <map>
#include <memory>

/* EU5 coats of arms are the very same Jomini CoAs CK3 and Vic3 use. We read them as written and render nothing:
 *
 *		SWE = {
 *			pattern = "pattern_solid.dds"
 *			color1 = "blue"
 *			color2 = "yellow"
 *			colored_emblem = { texture = "ce_crown.dds" color1 = color2 instance = { position = { 0.5 0.5 } scale = { 0.3 0.3 } } }
 *			sub = { parent = "sub_quartered" color1 = "red" instance = { offset = { 0.0 0.0 } scale = { 0.5 0.5 } } }
 *		}
 *
 * A sub is itself a coat of arms, usually little more than a parent (another coat, by key) recolored and squeezed into its instances.
 *
 * Colors are text, not commonItems::Color: colorN references mean something only inside the coat that draws them, and V3::FlagCrafter
 * resolves names against both games' palettes, keeping Vic3's own. Literals are parsed with commonItems::Color and written back as
 * "rgb { r g b }" (see Emblem.h).
 */

namespace EU5
{
class CoatOfArms: commonItems::parser
{
  public:
	CoatOfArms() = default;
	CoatOfArms(std::istream& theStream, const std::string& description); // "Coat of arms FRA", for warnings

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getPattern() const { return pattern; }
	[[nodiscard]] const auto& getColors() const { return colors; }
	[[nodiscard]] const auto& getTexturedEmblems() const { return texturedEmblems; }
	[[nodiscard]] const auto& getColoredEmblems() const { return coloredEmblems; }
	[[nodiscard]] const auto& getSubs() const { return subs; }
	[[nodiscard]] const auto& getInstances() const { return instances; }
	[[nodiscard]] const auto& getParent() const { return parent; }

  private:
	void registerKeys(const std::string& description);

	std::string pattern;								 // pattern_solid.dds. Empty if missing or a template list.
	std::map<std::string, std::string> colors; // color1 -> "red". Up to color5.
	std::vector<Emblem> texturedEmblems;
	std::vector<Emblem> coloredEmblems;
	std::vector<std::shared_ptr<CoatOfArms>> subs; // These are sub-coatsofarms. They are recursive!
	std::vector<EmblemInstance> instances;			  // Used to position sub-coats.
	std::string parent;									  // Another coat by key, drawn underneath. Used in subs.
};
} // namespace EU5

#endif // EU5_COAT_OF_ARMS_H
