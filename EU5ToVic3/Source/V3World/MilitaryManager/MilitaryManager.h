#ifndef MILITARY_MANAGER_H
#define MILITARY_MANAGER_H
#include "Loaders/LawLoader/Law.h"
#include "ModLoader/ModFilesystem.h"
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

/* Armies and fleets. EU5 keeps every regiment and ship with its owner and home location. We map each to a Vic3 combat unit or
 * ship type by its category and its owner's technology, put regiments in the state of their home, and scale it all so the
 * world holds as many battalions and ships as vanilla's 1836 does. Regiments count by their strength. Levies come out as conscripts.
 * Vic3 raises the barracks for combat units by itself, so military formations are all we write. One army per strategic region a
 * country has troops in, one fleet per country.
 */

namespace EU5
{
class World;
}
namespace mappers
{
class ProvinceMapper;
class UnitTypeMapper;
} // namespace mappers
namespace V3
{
class ClayManager;
class Country;

struct CombatUnit
{
	std::string type;
	std::string stateName;
	bool conscript = false;
	int count = 0;
	bool operator==(const CombatUnit&) const = default;
};

struct MilitaryFormation
{
	bool fleet = false;
	std::string hqRegion;
	std::vector<CombatUnit> combatUnits; // armies
	std::map<std::string, int> ships;	 // fleets: ship type -> count
};

class MilitaryManager
{
  public:
	MilitaryManager() = default;

	// Battalions and ships in vanilla's history/military_formations. That's the world's size we aim for.
	void countVanillaForces(const commonItems::ModFilesystem& modFS);
	void countVanillaForces(std::istream& theStream);
	void setVanillaForces(const int battalions, const int ships)
	{
		vanillaBattalions = battalions;
		vanillaShips = ships;
	}

	void convertForces(const EU5::World& sourceWorld,
		 const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const ClayManager& clayManager,
		 const mappers::ProvinceMapper& provinceMapper,
		 const mappers::UnitTypeMapper& unitTypeMapper,
		 const std::map<std::string, Law>& lawsMap);

	// The steps of convertForces. Regiments and ships are tallied by V3 tag and the state of their home, then scaled and raised.
	// Countries without land raise nothing and don't count towards the world's forces.
	void addRegiments(const std::string& tag, const std::string& stateName, const std::string& category, bool levy, double strength);
	void addShips(const std::string& tag, const std::string& stateName, const std::string& category, int count);
	void raiseForces(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const ClayManager& clayManager,
		 const mappers::UnitTypeMapper& unitTypeMapper,
		 const std::map<std::string, Law>& lawsMap);

	[[nodiscard]] auto getVanillaBattalions() const { return vanillaBattalions; }
	[[nodiscard]] auto getVanillaShips() const { return vanillaShips; }
	[[nodiscard]] const auto& getFormations() const { return formations; } // tag -> formations

  private:
	[[nodiscard]] static std::optional<int> getLawCap(const Country& country, const std::string& building, const std::map<std::string, Law>& lawsMap);
	void sumForces(const std::map<std::string, std::shared_ptr<Country>>& countries);

	int vanillaBattalions = 0;
	int vanillaShips = 0;
	double eu5Strength = 0; // of all regiments
	int eu5Ships = 0;
	std::map<std::string, std::map<std::tuple<std::string, std::string, bool>, double>> regiments; // tag -> (state, category, levy) -> strength
	std::map<std::string, std::map<std::pair<std::string, std::string>, int>> ships;					  // tag -> (state, category) -> count

	std::map<std::string, std::vector<MilitaryFormation>> formations;
};
} // namespace V3

#endif // MILITARY_MANAGER_H
