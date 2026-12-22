#ifndef COUNTRY_MAPPING_H
#define COUNTRY_MAPPING_H
#include "Parser.h"

namespace mappers
{
class CountryMapping: commonItems::parser
{
  public:
	CountryMapping() = default;
	explicit CountryMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Tag() const { return eu5Tag; }
	[[nodiscard]] const auto& getV3Tag() const { return v3Tag; }
	[[nodiscard]] const auto& getName() const { return name; }

  private:
	void registerKeys();

	std::optional<std::string> eu5Tag;
	std::optional<std::string> v3Tag;
	std::optional<std::string> name;
};
} // namespace mappers

#endif // COUNTRY_MAPPING_H
