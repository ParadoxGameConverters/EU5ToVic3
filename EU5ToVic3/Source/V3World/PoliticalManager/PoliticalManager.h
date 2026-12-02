#ifndef POLITICAL_MANAGER_H
#define POLITICAL_MANAGER_H
#include "Loaders/VanillaCharacterLoader/VanillaCharacterLoader.h"
#include "Loaders/VanillaCountryHistoryLoader/VanillaCountryHistoryLoader.h"
#include "Loaders/VanillaDiplomacyLoader/VanillaDiplomacyLoader.h"
#include "Loaders/VanillaDiplomaticPlayLoader/VanillaDiplomaticPlayLoader.h"
#include "Loaders/VanillaPopulationHistoryLoader/VanillaPopulationHistoryLoader.h"
#include "ModLoader/ModFilesystem.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

/* PoliticalManager, ported from EU4ToVic3 only as far as the clay and pop pipeline needs it: the country container, vanilla countries,
 * EU5 country import (tags only), decentralized countries for leftover clay, and conversion of the countries that need no EU5 data.
 *
 * TODO: EU5 - deferred until EU5 source data and the relevant mappers exist:
 *  - mapper loading for population setup, idea effects, tech setup, laws, diplomacy, character traits, colonial tags, tiers,
 *    IG ideologies, AI strategies and secret goals, major formables
 *  - convertAllCountries for EU5-sourced countries (convertFromEU5Country), westernization, tech, laws, institutions
 *  - diplomacy, power blocs, rivals, truces, characters, colonial tag replacement, incorporation, treaty ports, colonial claims
 *  - formables, releasables, IG ideologies, AI
 */

namespace EU5
{
class Country;
} // namespace EU5
namespace mappers
{
class CountryMapper;
} // namespace mappers
namespace V3
{
struct Demographic;
class Country;
class SubState;
class PopManager;
class ClayManager;
class LocalizationLoader;
class PoliticalManager
{
  public:
	using CulturalSubStates = std::map<std::string, std::vector<std::shared_ptr<SubState>>>; // culture -> substates

	PoliticalManager() = default;

	void initializeVanillaCountries(const commonItems::ModFilesystem& modFS, const commonItems::ModFilesystem& vanillaFS);
	void loadCountryMapper(const std::shared_ptr<mappers::CountryMapper>& theCountryMapper);
	void importEU5Countries(const std::map<std::string, std::shared_ptr<EU5::Country>>& eu5Countries);
	void generateDecentralizedCountries(const ClayManager& clayManager, const PopManager& popManager);
	void convertAllCountries(const LocalizationLoader& v3LocLoader) const;
	void addCountry(const std::pair<std::string, std::shared_ptr<Country>>& country) { countries.emplace(country); }

	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] std::shared_ptr<Country> getCountry(const std::string& v3Tag) const;
	[[nodiscard]] int getWorldPopCount() const;
	[[nodiscard]] static int getCountriesPopCount(std::vector<std::shared_ptr<Country>> theCountries);
	[[nodiscard]] bool isTagDecentralized(const std::string& v3Tag) const;

  private:
	void generateDecentralizedCountry(const std::string& culture, const std::vector<std::shared_ptr<SubState>>& subStates);
	static CulturalSubStates sortSubStatesByCultures(const ClayManager& clayManager, const PopManager& popManager);
	static std::string getDominantDemographic(const std::vector<Demographic>& demographics);

	std::map<std::string, std::shared_ptr<Country>> countries;

	std::shared_ptr<mappers::CountryMapper> countryMapper;
	VanillaDiplomacyLoader vanillaDiplomacyLoader;
	VanillaCountryHistoryLoader vanillaCountryHistoryLoader;
	VanillaPopulationHistoryLoader vanillaPopulationHistoryLoader;
	VanillaCharacterLoader vanillaCharacterLoader;
	VanillaDiplomaticPlayLoader vanillaDiplomaticPlayLoader;
};
} // namespace V3
#endif // POLITICAL_MANAGER_H
