#ifndef PROVINCE_MAPPER_H
#define PROVINCE_MAPPER_H
#include "Parser.h"
#include "ProvinceMappingsVersion.h"
#include <filesystem>
#include <map>

namespace mappers
{
class ProvinceMapper: commonItems::parser
{
  public:
	ProvinceMapper() = default;
	void loadProvinceMappings(const std::filesystem::path& fileName);
	void loadProvinceMappings(std::istream& theStream);

	[[nodiscard]] std::vector<std::string> getEU5Locations(const std::string& v3Province) const;
	[[nodiscard]] std::vector<std::string> getV3Provinces(const std::string& eu5Location) const;
	[[nodiscard]] const std::vector<std::string>* getEU5LocationsPtr(const std::string& v3Province) const;
	[[nodiscard]] const std::vector<std::string>* getV3ProvincesPtr(const std::string& eu5Location) const;
	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();
	void createMappings();

	std::map<std::string, std::vector<std::string>> V3ToEU5LocationMap;
	std::map<std::string, std::vector<std::string>> EU5ToVic3ProvinceMap;
	std::vector<ProvinceMapping> mappings;
};
} // namespace mappers

#endif // PROVINCE_MAPPER_H
