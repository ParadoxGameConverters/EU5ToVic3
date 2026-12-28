#ifndef EU5_COUNTRY_NAME_H
#define EU5_COUNTRY_NAME_H
#include "Parser.h"

/* country_name in a country's save block. Most countries are plainly named: country_name=SWE. Formed and renamed ones get a block:
 *		country_name={ name="nomlaki_province" override_name="POL" override_adj="POL_ADJ" key={ Adjective="..." Custom_Name="Polish California" } }
 * Rebels name themselves after whom they rose against: name="CIVILWAR_FACTION_nobles_estate_NAME" ("$ADJ$ Nobles") with
 * bases={ Base="DGH" }, a tag, or a location (Base="oronckota"). A base may be a block too: Base={ name="POM" key={ Adjective="POM_ADJ" } }.
 * Names and adjectives are localization keys, and an override beats what it overrides. Custom_Name is what the player typed in when
 * renaming the country, as plain text.
 */

namespace EU5
{
class CountryName: commonItems::parser
{
  public:
	explicit CountryName(std::istream& theStream);

	[[nodiscard]] const auto& getNameKey() const { return overrideName.empty() ? name : overrideName; }
	[[nodiscard]] const auto& getAdjectiveKey() const { return overrideAdjective.empty() ? adjective : overrideAdjective; }
	[[nodiscard]] const auto& getPlayerGivenName() const { return playerGivenName; }
	[[nodiscard]] const auto& getBase() const { return base; }

  private:
	void registerKeys();

	parser keyParser;
	parser basesParser;

	std::string name;
	std::string overrideName;
	std::string adjective;
	std::string overrideAdjective;
	std::string base;				  // bases={ Base="DGH" }: whose adjective $ADJ$ in the name stands for
	std::string playerGivenName; // key={ Custom_Name="Polish California" }: what the player typed in, plain text. It beats every other name.
};
} // namespace EU5

#endif // EU5_COUNTRY_NAME_H
