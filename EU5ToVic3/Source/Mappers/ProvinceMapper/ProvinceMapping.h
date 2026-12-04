#ifndef PROVINCE_MAPPING_H
#define PROVINCE_MAPPING_H
#include "Parser.h"

namespace mappers
{
class ProvinceMapping: commonItems::parser
{
  public:
	ProvinceMapping() = default;
	explicit ProvinceMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Locations() const { return eu5Locations; }
	[[nodiscard]] const auto& getV3Provinces() const { return v3Provinces; }

  private:
	void registerKeys();

	std::vector<std::string> eu5Locations; // EU5 location names, not IDs. IDs shift between EU5 versions, names don't (as much).
	std::vector<std::string> v3Provinces;
};
} // namespace mappers

#endif // PROVINCE_MAPPING_H
