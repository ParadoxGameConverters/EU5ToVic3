#ifndef EU5_EMBLEM_H
#define EU5_EMBLEM_H
#include "EmblemInstance.h"
#include "Parser.h"
#include <map>

/* A colored or textured emblem of a coat of arms. Colors stay as written: a named color ("red"), a reference to the coat's own colors
 * ("color2"), or a literal we normalize to "rgb { r g b }". V3::FlagCrafter sorts them out when it translates the coat.
 *
 * We don't store them as commonItems::Color. A colorN reference is a Jomini coat of arms thing commonItems knows nothing about, and it
 * means something only inside the coat that draws it. From EU5's 00_subs.txt and pre_scripted_countries.txt:
 *
 *		sub_border_roundelly = {
 *			color1 = "red"
 *			color2 = "white"
 *			colored_emblem = { texture = "ce_border.dds" color1 = color1 color2 = color1 }
 *			colored_emblem = { texture = "ce_roundel.dds" color1 = color2 color2 = color2 instance = { ... } }
 *		}
 *		ALE = {
 *			...
 *			sub = { parent = "sub_border_roundelly" color1 = "red_mid" color2 = "white" }
 *		}
 *
 * On its own sub_border_roundelly has a red border; in Alencon's (ALE) the same border is red_mid. Resolve color1 to "red" while loading
 * and every coat that recolors the parent loses its colors. So references stay as written, and Vic3, which has the same parent/sub
 * mechanism, resolves them per coat. Names we could resolve here against EU5's named colors, but FlagCrafter keeps the ones Vic3 also
 * has ("red" stays Vic3's red, to sit right with Vic3's own flags), and only it knows Vic3's palette. Literals do go through
 * commonItems::Color, to parse rgb/hsv/hsv360/hex, and come back out as an rgb string.
 */

namespace EU5
{
// Reads one CoA color value: a name, a colorN reference, or a literal color (rgb/hsv/hsv360/hex) as "rgb { r g b }".
// Template lists (list "normal_colors") and broken literals come back empty, as there's nothing for us to carry over.
[[nodiscard]] std::optional<std::string> readCoAColor(std::istream& theStream, const std::string& description); // description: whose color, for warnings

class Emblem: commonItems::parser
{
  public:
	Emblem() = default;
	Emblem(std::istream& theStream, const std::string& description); // "Coat of arms FRA", for warnings

	[[nodiscard]] const auto& getTexture() const { return texture; }
	[[nodiscard]] const auto& getColors() const { return colors; }
	[[nodiscard]] const auto& getMask() const { return mask; }
	[[nodiscard]] const auto& getInstances() const { return instances; }

  private:
	void registerKeys(const std::string& description);

	std::string texture;								 // ce_lion.dds. Empty if it was a template list.
	std::map<std::string, std::string> colors; // color1 -> "red"
	std::vector<int> mask;							 // which pattern color areas the emblem is drawn on.
	std::vector<EmblemInstance> instances;
};
} // namespace EU5

#endif // EU5_EMBLEM_H
