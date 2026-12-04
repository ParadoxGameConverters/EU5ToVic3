#ifndef BUILDING_MAPPER_H
#define BUILDING_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

namespace mappers
{
class BuildingMapper: commonItems::parser
{
  public:
	BuildingMapper() = default;
	void loadBuildingMappings(const std::filesystem::path& filePath);
	void loadBuildingMappings(std::istream& theStream);

	[[nodiscard]] std::set<std::string> getVic3Buildings(const std::string& eu5Building) const;
	[[nodiscard]] std::set<std::string> getVic3BuildingsForRawMaterial(const std::string& rawMaterial) const;

  private:
	void registerKeys();

	std::map<std::string, std::set<std::string>> mappings;	 // eu5 building type -> vic3 buildings it nudges
	std::map<std::string, std::set<std::string>> rawMappings; // eu5 location raw material -> vic3 buildings it nudges
};
} // namespace mappers

#endif // BUILDING_MAPPER_H