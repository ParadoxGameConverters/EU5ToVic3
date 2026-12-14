#ifndef EU5_EMBLEM_H
#define EU5_EMBLEM_H
#include "EmblemInstance.h"
#include "Parser.h"
#include <map>

/* A colored or textured emblem of a coat of arms. Colors stay as written, as they can be a named color ("red"), a reference to the coat's own
 * colors ("color2"), or a literal we normalize to "rgb { r g b }". It's Vic3 side's job to figure out what each means over there.
 */

namespace EU5
{
// Reads one CoA color value: a name, a colorN reference, or a literal color (rgb/hsv/hsv360/hex) as "rgb { r g b }".
// Template lists (list "normal_colors") and broken literals come back empty, as there's nothing for us to carry over.
[[nodiscard]] std::optional<std::string> readCoAColor(std::istream& theStream);

class Emblem: commonItems::parser
{
  public:
	Emblem() = default;
	explicit Emblem(std::istream& theStream);

	[[nodiscard]] const auto& getTexture() const { return texture; }
	[[nodiscard]] const auto& getColors() const { return colors; }
	[[nodiscard]] const auto& getMask() const { return mask; }
	[[nodiscard]] const auto& getInstances() const { return instances; }

  private:
	void registerKeys();

	std::string texture;								 // ce_lion.dds. Empty if it was a template list.
	std::map<std::string, std::string> colors; // color1 -> "red"
	std::vector<int> mask;							 // which pattern color areas the emblem is drawn on.
	std::vector<EmblemInstance> instances;
};
} // namespace EU5

#endif // EU5_EMBLEM_H
