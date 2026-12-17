#ifndef EU5_LOCATION_H
#define EU5_LOCATION_H
#include "EU5Pop.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* A Location is the smallest unit of land in EU5.
 *
 * Where it comes from: the save stores locations as locations={ locations={ 1={...} 2={...} } }. The number is the location's ID,
 * and it is not written next to a name. To get the name, look it up in metadata compatibility.locations, a plain list of names,
 * counting from 1: the first name there is ID 1, the second is ID 2, and so on.
 *
 * What it holds: references to other things, all as numeric IDs, never as names:
 *   - owner, controller and cores: country IDs
 *   - culture: an ID in culture_manager
 *   - religion: an ID in religion_manager
 *   - pops: IDs in the population database
 * We store these IDs unchanged. The World's linker later resolves them to the actual tags, names and pops.
 *
 * Owner and controller are optional. Seas, lakes and wastelands have no owner, and the save simply leaves the field out. Do not
 * use 0 to mean "no owner": ID 0 is a real country (DUMMY). An empty optional is the only way to say "nobody owns this".
 */

namespace EU5
{
class Location: commonItems::parser
{
  public:
	Location() = default;
	explicit Location(int theLocationID, std::string theLocationName);

	void parseData(std::istream& theStream);

	[[nodiscard]] int getID() const { return locID; }
	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }
	[[nodiscard]] const auto& getControllerID() const { return controllerID; }
	[[nodiscard]] double getDevelopment() const { return development; }
	[[nodiscard]] double getControl() const { return control; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getLanguage() const { return language; }
	[[nodiscard]] const auto& getDialect() const { return dialect; }
	[[nodiscard]] const auto& getRank() const { return rank; }
	[[nodiscard]] const auto& getRawMaterial() const { return rawMaterial; }
	[[nodiscard]] const auto& getCoreIDs() const { return coreIDs; }
	[[nodiscard]] const auto& getCultureID() const { return cultureID; }
	[[nodiscard]] const auto& getReligionID() const { return religionID; }
	[[nodiscard]] const auto& getPopIDs() const { return popIDs; }

	// Linked data. The save refers to countries by ID only, so tags (and pops, buildings...) are filed by the linker later.
	[[nodiscard]] const auto& getOwnerTag() const { return ownerTag; }
	[[nodiscard]] const auto& getControllerTag() const { return controllerTag; }
	[[nodiscard]] const auto& getCores() const { return cores; }
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] const auto& getPops() const { return pops; }
	[[nodiscard]] const auto& getBuildingLevels() const { return buildingLevels; }
	[[nodiscard]] const auto& getCapitals() const { return capitals; }
	[[nodiscard]] auto isSea() const { return sea; }
	[[nodiscard]] auto isLake() const { return lake; }
	[[nodiscard]] auto isImpassable() const { return impassable; }
	[[nodiscard]] auto isNonOwnable() const { return nonOwnable; }
	[[nodiscard]] auto isCoastal() const { return coastal; }
	[[nodiscard]] double getPopulation() const;

	void setOwnerTag(const std::string& theTag) { ownerTag = theTag; }
	void setControllerTag(const std::string& theTag) { controllerTag = theTag; }
	void addCore(const std::string& theTag) { cores.emplace(theTag); }
	void setCores(const std::set<std::string>& theCores) { cores = theCores; }
	void setCulture(const std::string& theCulture) { culture = theCulture; }
	void setReligion(const std::string& theReligion) { religion = theReligion; }
	void addPop(const Pop& thePop) { pops.emplace_back(thePop); }
	void setPops(const std::vector<Pop>& thePops) { pops = thePops; }
	void addBuilding(const std::string& theBuilding, int theLevel = 1);
	void addCapital(const std::string& theTag) { capitals.emplace(theTag); } // This location is capital of these tags.
	// A country took another tag. Whatever we said of the old one, we say of the new.
	void retagCountry(const std::string& oldTag, const std::string& newTag);
	void setSea() { sea = true; }
	void setLake() { lake = true; }
	void setImpassable() { impassable = true; }
	void setNonOwnable() { nonOwnable = true; }
	void setCoastal() { coastal = true; }
	void setDevelopment(const double theDevelopment) { development = theDevelopment; }

  private:
	void registerKeys();

	parser populationParser;

	int locID = 0;
	std::string name;

	std::optional<int> ownerID;
	std::optional<int> controllerID;
	double development = 0;
	double control = 0; // 0-1, how much of a grip the owner has on the place.

	std::string language;
	std::string dialect;
	std::string rank;			 // rural_settlement, town, city, megalopolis
	std::string rawMaterial; // the RGO good: clay, fish, wheat...

	std::set<int> coreIDs;
	std::optional<int> cultureID;	 // dominant culture of the location
	std::optional<int> religionID; // dominant religion of the location
	std::vector<long long> popIDs;

	// linked data
	std::string ownerTag;
	std::string controllerTag;
	std::set<std::string> cores;
	std::string culture;
	std::string religion;
	std::vector<Pop> pops;
	std::map<std::string, int> buildingLevels; // building type, sum of levels of all such buildings here.
	std::set<std::string> capitals;
	bool sea = false;
	bool lake = false;
	bool impassable = false; // wastelands of all sorts
	bool nonOwnable = false; // corridors and trails nobody can own
	bool coastal = false;	 // has a port
};
} // namespace EU5

#endif // EU5_LOCATION_H
