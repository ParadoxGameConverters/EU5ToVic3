#ifndef EU5_LOCATION_H
#define EU5_LOCATION_H
#include "EU5Pop.h"
#include <set>
#include <string>
#include <vector>

namespace EU5
{
class Location: commonItems::parser
{
  public:
	Location() = default;
	explicit Location(int theLocationID, std::string theLocationName);

	void parseData(std::istream& theStream);

	[[nodiscard]] int getID() const { return locID; }
	[[nodiscard]] int getOwnerID() const { return ownerID; }
	[[nodiscard]] int getControllerID() const { return controllerID; }
	[[nodiscard]] double getDevelopment() const { return development; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getLanguage() const { return language; }
	[[nodiscard]] const auto& getDialect() const { return dialect; }
	[[nodiscard]] const auto& getRank() const { return rank; }
	[[nodiscard]] const auto& getCoreIDs() const { return coreIDs; }

	// Linked data. The save refers to countries by ID only, so tags (and pops, buildings...) are filed by the linker later.
	[[nodiscard]] const auto& getOwnerTag() const { return ownerTag; }
	[[nodiscard]] const auto& getCores() const { return cores; }
	[[nodiscard]] const auto& getPops() const { return pops; }
	[[nodiscard]] const auto& getBuildings() const { return buildings; }
	[[nodiscard]] const auto& getCapitals() const { return capitals; }
	[[nodiscard]] auto isSea() const { return sea; }
	[[nodiscard]] auto isLake() const { return lake; }
	[[nodiscard]] auto isImpassable() const { return impassable; }
	[[nodiscard]] auto isNonOwnable() const { return nonOwnable; }
	[[nodiscard]] auto isCoastal() const { return coastal; }
	[[nodiscard]] double getPopulation() const;
	[[nodiscard]] double getLocationWeight() const;

	void setOwnerTag(const std::string& theTag) { ownerTag = theTag; }
	void addCore(const std::string& theTag) { cores.emplace(theTag); }
	void setCores(const std::set<std::string>& theCores) { cores = theCores; }
	void addPop(const Pop& thePop) { pops.emplace_back(thePop); }
	void setPops(const std::vector<Pop>& thePops) { pops = thePops; }
	void addBuilding(const std::string& theBuilding) { buildings.emplace(theBuilding); }
	void addCapital(const std::string& theTag) { capitals.emplace(theTag); } // This location is capital of these tags.
	void setSea() { sea = true; }
	void setLake() { lake = true; }
	void setImpassable() { impassable = true; }
	void setNonOwnable() { nonOwnable = true; }
	void setCoastal() { coastal = true; }
	void setDevelopment(const double theDevelopment) { development = theDevelopment; }

  private:
	void registerKeys();

	int locID = 0;
	std::string name;

	int ownerID = 0;
	int controllerID = 0;
	double development = 0;

	std::string language;
	std::string dialect;
	std::string rank;

	std::set<int> coreIDs;

	// linked data
	std::string ownerTag;
	std::set<std::string> cores;
	std::vector<Pop> pops;
	std::set<std::string> buildings;
	std::set<std::string> capitals;
	bool sea = false;
	bool lake = false;
	bool impassable = false; // wastelands of all sorts
	bool nonOwnable = false; // corridors and trails nobody can own
	bool coastal = false;	 // has a port
};
} // namespace EU5

#endif // EU5_LOCATION_H
