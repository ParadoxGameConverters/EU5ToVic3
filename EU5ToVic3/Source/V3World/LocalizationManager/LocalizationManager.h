#ifndef LOCALIZATION_MANAGER_H
#define LOCALIZATION_MANAGER_H
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "ReligionMapper/ReligionDefinitionLoader/ReligionDef.h"
#include <map>
#include <memory>
#include <string>

/* The texts our mod brings along: names of countries, religions, cultures, their people and characters, in each language Vic3 speaks.
 * What the game already has a text for keeps it. Where we have none in some language, english stands in.
 */

namespace V3
{
class Country;
class LocalizationLoader;
class LocalizationManager
{
  public:
	using Locs = std::map<std::string, std::map<std::string, std::string>>; // language -> key -> text

	LocalizationManager() = default;
	void localizeCountries(const std::map<std::string, std::shared_ptr<Country>>& countries, const LocalizationLoader& knownLocs);
	void localizeReligions(const std::map<std::string, mappers::ReligionDef>& religions, const LocalizationLoader& knownLocs);
	void localizeCultures(const std::map<std::string, mappers::CultureDef>& cultures, const LocalizationLoader& knownLocs);
	void localizeCharacters(const std::map<std::string, std::shared_ptr<Country>>& countries, const LocalizationLoader& knownLocs);

	[[nodiscard]] const auto& getCountryLocs() const { return countryLocs; }
	[[nodiscard]] const auto& getReligionLocs() const { return religionLocs; }
	[[nodiscard]] const auto& getCultureLocs() const { return cultureLocs; }
	[[nodiscard]] const auto& getCultureNameLocs() const { return cultureNameLocs; }
	[[nodiscard]] const auto& getCharacterLocs() const { return characterLocs; }

  private:
	Locs countryLocs;
	Locs religionLocs;
	Locs cultureLocs;
	Locs cultureNameLocs; // names of people in generated cultures' name lists
	Locs characterLocs;
};
} // namespace V3

#endif // LOCALIZATION_MANAGER_H
