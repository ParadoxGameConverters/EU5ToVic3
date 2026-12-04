#ifndef COUNTRY_DEFINITION_LOADER_H
#define COUNTRY_DEFINITION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>
#include <string>

namespace V3
{
class Country;
class CountryDefinitionLoader: commonItems::parser
{
  public:
	CountryDefinitionLoader() = default;

	void loadCommonCountries(const commonItems::ModFilesystem& modFS);
	void reloadCommonCountries(const commonItems::ModFilesystem& vanillaFS);
	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] const auto& getDynamicTags() const { return dynamicTags; }

  private:
	void registerKeys();
	void registerReloadKeys();

	std::map<std::string, std::shared_ptr<Country>> countries;
	std::set<std::string> dynamicTags; // D00..D99, vanilla's tags for countries spawned mid-game.
};
} // namespace V3
#endif // COUNTRY_DEFINITION_LOADER_H