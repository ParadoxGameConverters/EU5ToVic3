#ifndef UNIT_TYPE_MAPPER_H
#define UNIT_TYPE_MAPPER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <filesystem>
#include <map>
#include <set>

/* EU5 unit categories (army_light_infantry, navy_heavy_ship...) to Vic3 combat unit and ship types, best first. A country gets the
 * first one it has the technology for, so the last one of each link should need none. We read the technologies from Vic3's own
 * combat_unit_types and ship_types, so the configurable needs no upkeep when Paradox moves them around.
 */

namespace mappers
{
class UnitTypeMapper: commonItems::parser
{
  public:
	UnitTypeMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);
	void loadVic3UnitTypes(const commonItems::ModFilesystem& modFS);
	void loadVic3UnitTypes(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> matchUnitType(const std::string& eu5Category, const std::set<std::string>& techs) const;
	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();
	void registerVic3Keys();

	std::map<std::string, std::vector<std::string>> mappings;			  // eu5 category -> vic3 types, best first
	std::map<std::string, std::set<std::string>> unlockingTechnologies; // vic3 type -> any of these unlocks it
};
} // namespace mappers

#endif // UNIT_TYPE_MAPPER_H
