#ifndef EU5_DEFAULT_MAP_PARSER_H
#define EU5_DEFAULT_MAP_PARSER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>

/* in_game/map_data/default.map tells us which locations are water, which are impassable and which can never be owned, by name.
 * It also names the ports file (ports.csv), which lists every land location that has a port and the sea zone it opens to.
 * That's our "coastal".
 *
 * Nothing else in the game says this. location_templates.txt gives every location a topography (ocean, lakes, mountain_wasteland...),
 * and the topography types in common/topography carry is_lake, but no flag for water, impassable or ownable. The two mostly agree, and
 * where they don't, we take default.map's word, as it's the only one of the two that is about this at all:
 *		nwetwe_salt_pan		salt_pans (is_lake) in the template, impassable_mountains here: dry land nobody crosses.
 *		patos_lagoon			lakes in the template, sea_zones here: the lagoon opens to the Atlantic.
 *		xonuu, ust_nera...	mountain_wasteland in the template, in no list here: land like any other.
 * default.map also lists 47 locations as both sea_zones and impassable_mountains (ocean_wasteland in the template). They
 * are both, and everyone downstream asks about water first. A few names appear twice in one list (sabine_lake under lakes); sets don't
 * mind.
 *
 * ports.csv in 1.4 gives every passable coastal land location exactly one port. Only three impassable locations have one too
 * (revillagigedo_islands, nga_pu_toru, mallum_atoll).
 *
 * default.map also names the adjacencies file (adjacencies.csv): the sea crossings between land locations that don't touch on the map,
 * such as messina;reggiocal over the Strait of Messina. Our location adjacencies come from locations.png alone, so they lack these.
 */

namespace EU5
{
class DefaultMapParser: commonItems::parser
{
  public:
	DefaultMapParser() = default;

	void loadDefaultMap(const commonItems::ModFilesystem& modFS);
	void loadDefaultMap(std::istream& theStream);
	void loadPorts(std::istream& theStream);
	void loadCrossings(std::istream& theStream);

	[[nodiscard]] const auto& getSeas() const { return seas; }
	[[nodiscard]] const auto& getLakes() const { return lakes; }
	[[nodiscard]] const auto& getImpassables() const { return impassables; }
	[[nodiscard]] const auto& getNonOwnables() const { return nonOwnables; }
	[[nodiscard]] const auto& getPorts() const { return ports; }
	[[nodiscard]] const auto& getPortsFileName() const { return portsFileName; }
	[[nodiscard]] const auto& getCrossings() const { return crossings; }
	[[nodiscard]] const auto& getAdjacenciesFileName() const { return adjacenciesFileName; }

	[[nodiscard]] bool isSea(const std::string& location) const { return seas.contains(location); }
	[[nodiscard]] bool isLake(const std::string& location) const { return lakes.contains(location); }
	[[nodiscard]] bool isImpassable(const std::string& location) const { return impassables.contains(location); }
	[[nodiscard]] bool isNonOwnable(const std::string& location) const { return nonOwnables.contains(location); }
	[[nodiscard]] bool isCoastal(const std::string& location) const { return ports.contains(location); }

  private:
	void registerKeys();
	void loadPortsFile(const commonItems::ModFilesystem& modFS);
	void loadCrossingsFile(const commonItems::ModFilesystem& modFS);
	static void readMapFileName(std::istream& theStream, std::string& fileName);

	std::set<std::string> seas;
	std::set<std::string> lakes;
	std::set<std::string> impassables;							  // impassable_mountains, which are mostly not mountains but wastelands of all kinds.
	std::set<std::string> nonOwnables;							  // non_ownable, desert corridors and trails and such.
	std::map<std::string, std::set<std::string>> ports;	  // land location -> sea zones it has ports to
	std::map<std::string, std::set<std::string>> crossings; // land location -> land locations across the water, both ways

	std::string portsFileName = "ports.csv";
	std::string adjacenciesFileName = "adjacencies.csv";
};
} // namespace EU5

#endif // EU5_DEFAULT_MAP_PARSER_H
