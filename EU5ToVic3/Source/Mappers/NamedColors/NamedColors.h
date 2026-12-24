#ifndef NAMED_COLORS_H
#define NAMED_COLORS_H
#include "Color.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
extern commonItems::Color::Factory laFabricaDeColor;

namespace mappers
{
class NamedColors: commonItems::parser
{
  public:
	NamedColors() = default;
	void loadColors(const commonItems::ModFilesystem& modFS);
	void loadColors(std::istream& theStream, const std::string& fileName);

  private:
	void registerKeys(const std::string& fileName);
};
} // namespace mappers

#endif // NAMED_COLORS_H
