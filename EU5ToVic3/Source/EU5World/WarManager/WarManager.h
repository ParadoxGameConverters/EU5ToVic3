#ifndef EU5_WAR_MANAGER_H
#define EU5_WAR_MANAGER_H
#include "EU5War.h"
#include "Parser.h"
#include <map>

namespace EU5
{
class CountryManager;
class WarManager: commonItems::parser
{
  public:
	WarManager() = default;

	void loadWars(std::istream& theStream);
	void linkCountries(const CountryManager& countryManager);

	[[nodiscard]] const auto& getWars() const { return wars; }

  private:
	void registerKeys();

	parser databaseParser;

	std::map<long long, std::shared_ptr<War>> wars;
};
} // namespace EU5

#endif // EU5_WAR_MANAGER_H
