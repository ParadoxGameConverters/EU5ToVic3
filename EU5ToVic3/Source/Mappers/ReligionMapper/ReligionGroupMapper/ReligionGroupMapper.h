#ifndef RELIGION_GROUP_MAPPER_H
#define RELIGION_GROUP_MAPPER_H
#include "Parser.h"
#include "ReligionGroupMapping.h"
#include <filesystem>

namespace mappers
{
class ReligionGroupMapper: commonItems::parser
{
  public:
	ReligionGroupMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<ReligionGroupMapping> getMappingForEU5ReligionGroup(const std::string& eu5ReligionGroup) const;

  private:
	void registerKeys();

	std::vector<ReligionGroupMapping> mappings;
};
} // namespace mappers

#endif // RELIGION_GROUP_MAPPER_H
