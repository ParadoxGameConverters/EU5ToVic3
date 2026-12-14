#ifndef EU5_COUNTRY_SETUP_H
#define EU5_COUNTRY_SETUP_H
#include "Color.h"
#include "Parser.h"

namespace EU5
{
class CountrySetup: commonItems::parser
{
  public:
	CountrySetup() = default;
	CountrySetup(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getSecondaryColor() const { return secondaryColor; }
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] const auto& getTag() const { return tag; } // only formables say whose they are.

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	std::optional<commonItems::Color> color;
	std::optional<commonItems::Color> secondaryColor; // color2, used for flags and such
	std::string culture;										  // culture_definition, the culture the tag is "about", not what it has.
	std::string religion;									  // religion_definition, ditto.
	std::string tag;
};
} // namespace EU5

#endif // EU5_COUNTRY_SETUP_H
