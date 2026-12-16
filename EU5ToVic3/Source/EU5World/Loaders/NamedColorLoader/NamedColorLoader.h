#ifndef EU5_NAMED_COLOR_LOADER_H
#define EU5_NAMED_COLOR_LOADER_H
#include "Color.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

/* EU5 refers to almost all of its colors by name (color = map_FRA, color = religion_catholic), and keeps the actual values in
 * main_menu/common/named_colors. We keep these in our own color factory, apart from laFabricaDeColor, as Vic3 has its own named
 * colors and a "red" in one game need not be a "red" in the other.
 */

namespace EU5
{
class NamedColorLoader: commonItems::parser
{
  public:
	NamedColorLoader() = default;

	void loadNamedColors(const commonItems::ModFilesystem& modFS);
	void loadNamedColors(std::istream& theStream);

	[[nodiscard]] const auto& getColorFactory() const { return colorFactory; }

	// Reads a color as the factory would, but clamps rgb components to 0-255 first, quietly: vanilla's map_SKO = rgb { 201 19 700 }
	// becomes rgb { 201 19 255 } without the factory's warning, as players can't fix EU5's files.
	static commonItems::Color readColor(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

  private:
	void registerKeys();

	parser colorsParser;

	commonItems::Color::Factory colorFactory;
};
} // namespace EU5

#endif // EU5_NAMED_COLOR_LOADER_H
