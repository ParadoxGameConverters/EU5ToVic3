#ifndef EU5_PROVINCE_MANAGER_H
#define EU5_PROVINCE_MANAGER_H
#include "EU5Location.h"
#include <map>

namespace EU5
{
class DefaultMapParser;
class CountryManager;
class CultureManager;
class ReligionManager;
class PopManager;
class BuildingManager;
class ProvinceManager: commonItems::parser
{
  public:
	ProvinceManager() = default;

	void loadProvinces(std::istream& theStream);
	void registerLocation(int theLocationID, const std::string& locationName);
	void classifyLocations(const DefaultMapParser& defaultMapParser) const;

	// the weave
	void linkCountries(const CountryManager& countryManager) const;
	void linkCultures(const CultureManager& cultureManager) const;
	void linkReligions(const ReligionManager& religionManager) const;
	void linkPops(const PopManager& popManager, const CountryManager& countryManager) const;
	void linkBuildings(const BuildingManager& buildingManager) const;

	[[nodiscard]] const auto& getSeenLocations() const { return seenLocations; }
	[[nodiscard]] const auto& getAllLocations() const { return locations; }
	[[nodiscard]] std::shared_ptr<Location> getSeenLocationByID(int theID) const;

  private:
	void registerKeys();
	void parseLocation(const std::string& numberString, std::istream& theStream);

	std::map<std::string, std::shared_ptr<Location>> seenLocations;
	std::map<int, std::shared_ptr<Location>> seenLocationsByID; // Same as above, keyed by ID. Save refers to locations by ID only.

	std::map<std::string, std::shared_ptr<Location>> locations;				// Those the save holds data for.
	std::map<std::string, std::shared_ptr<Location>> wastelands;			// Wastelands we DO care for but can't use as we'd use regular Locations.
	std::map<std::string, std::shared_ptr<Location>> discardedLocations; // RNW, lakes etc. Stuff we know about but don't care for.
};
} // namespace EU5

#endif // EU5_PROVINCE_MANAGER_H
