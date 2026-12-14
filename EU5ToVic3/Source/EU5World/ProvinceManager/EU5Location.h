#ifndef EU5_LOCATION_H
#define EU5_LOCATION_H
#include "EU5Pop.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* A Location is EU5's smallest piece of clay. The save lists them under locations={ locations={ 1={...} } }, keyed by an ID that is
 * the 1-based position of the location's name in metadata compatibility.locations. Everything inside refers to other things by ID:
 * owner, controller and cores are country IDs, culture and religion are culture_manager and religion_manager IDs, and pops are
 * population database IDs. We keep those as parsed, and the World's linker files the actual tags, names and pops later.
 *
 * Seas, lakes and wastelands have no owner at all, and ID 0 is a real country (DUMMY), so a missing owner is a missing owner.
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
	[[nodiscard]] double getLocationWeight() const;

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
