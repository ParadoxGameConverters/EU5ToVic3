#ifndef RELIGION_MAPPER_H
#define RELIGION_MAPPER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include "ReligionMapper/ReligionDefinitionLoader/ReligionDef.h"
#include <filesystem>
#include <map>
#include <optional>
#include <string>

/* ReligionMapper maps EU5 religions onto Vic3 religions through religion_map.txt. Whatever isn't mapped maps onto itself and gets
 * a Vic3 definition generated, with heritage, taboos and icon picked by its EU5 religion group (religion_group_map.txt), and color
 * and localization from EU5.
 */

namespace EU5
{
struct Religion;
class EU5LocalizationLoader;
} // namespace EU5
namespace mappers
{
class ReligionGroupMapper;
class ReligionDefinitionLoader;
class ReligionMapper: commonItems::parser
{
  public:
	ReligionMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getV3Religion(const std::string& eu5Religion) const;
	[[nodiscard]] const auto& getV3ReligionDefinitions() const { return vic3ReligionDefinitions; }

	void expandReligionMappings(const std::map<std::string, EU5::Religion>& eu5Religions);
	void generateReligionDefinitions(const commonItems::ModFilesystem& modFS,
		 const std::filesystem::path& groupMapPath,
		 const std::map<std::string, EU5::Religion>& eu5Religions,
		 const EU5::EU5LocalizationLoader& eu5Locs);

  private:
	void registerKeys();

	[[nodiscard]] static ReligionDef generateReligionDefinition(const std::string& v3ReligionName,
		 const ReligionGroupMapper& religionGroupMapper,
		 const ReligionDefinitionLoader& religionDefinitionLoader,
		 const EU5::Religion& eu5Religion,
		 const EU5::EU5LocalizationLoader& eu5Locs,
		 int& ungrouped);

	std::map<std::string, std::string> eu5ToV3ReligionMap;
	std::map<std::string, ReligionDef> vic3ReligionDefinitions;
};
} // namespace mappers

#endif // RELIGION_MAPPER_H
