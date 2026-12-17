#ifndef EU5_CONTINENT_H
#define EU5_CONTINENT_H
#include "SubContinent.h"

namespace EU5
{
class Continent: commonItems::parser
{
  public:
	Continent() = default;
	explicit Continent(std::istream& theStream);

	[[nodiscard]] const auto& getSubContinents() const { return subContinents; }
	[[nodiscard]] bool continentContainsLocation(const std::string& location) const;

  private:
	void registerKeys();

	std::map<std::string, std::shared_ptr<SubContinent>> subContinents;
};
} // namespace EU5

#endif // EU5_CONTINENT_H