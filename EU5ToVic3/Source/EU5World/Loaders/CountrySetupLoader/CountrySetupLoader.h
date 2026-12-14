#ifndef EU5_COUNTRY_SETUP_LOADER_H
#define EU5_COUNTRY_SETUP_LOADER_H
#include "CountrySetup.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>

/* EU5's answer to EU4's common/country_tags + common/countries: in_game/setup/countries lists every tag that can ever exist,
 * with its map color and the culture and religion it's "about". Names aren't here, they're plain localization keys: TAG and TAG_ADJ.
 * Who owns what, capitals, rulers and such at game start live in main_menu/setup/<startdate>/10_countries.txt, but the save
 * has the real deal so we don't bother with those.
 */

namespace EU5
{
class CountrySetupLoader: commonItems::parser
{
  public:
	CountrySetupLoader() = default;

	void loadCountrySetups(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory);
	void loadCountrySetups(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	// in_game/common/formable_countries: tags nobody starts as (GBR, RUS...) have their colors there, not in setup.
	void loadFormables(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory);
	void loadFormables(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getCountrySetups() const { return countrySetups; }
	[[nodiscard]] bool containsTag(const std::string& tag) const { return countrySetups.contains(tag); }
	[[nodiscard]] std::optional<commonItems::Color> getColor(const std::string& tag) const; // setup, else formable.
	[[nodiscard]] const auto& getFormables() const { return formables; }
	[[nodiscard]] std::optional<std::string> getCulture(const std::string& tag) const;
	[[nodiscard]] std::optional<std::string> getReligion(const std::string& tag) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void registerFormableKeys(const commonItems::Color::Factory& colorFactory);

	parser formablesParser;

	std::map<std::string, CountrySetup> countrySetups;
	std::map<std::string, CountrySetup> formables; // by the tag they form, not by their own key (RUS_f).
};
} // namespace EU5

#endif // EU5_COUNTRY_SETUP_LOADER_H
