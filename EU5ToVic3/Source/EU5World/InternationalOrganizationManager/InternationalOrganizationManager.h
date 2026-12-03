#ifndef EU5_INTERNATIONAL_ORGANIZATION_MANAGER_H
#define EU5_INTERNATIONAL_ORGANIZATION_MANAGER_H
#include "InternationalOrganization.h"
#include "Parser.h"
#include <map>
#include <memory>

/* international_organization_manager={ database={ ID={ ... } } }. See InternationalOrganization for what lives in there.
 *
 * Of all that, the converter wants the Holy Roman Empire (emperor, electors, members), the Middle Kingdom (who's the Celestial Emperor) and
 * the personal unions, which EU5 - unlike EU4 - doesn't keep as subjects in diplomacy, but as unions here.
 */

namespace EU5
{
class CountryManager;
class InternationalOrganizationManager: commonItems::parser
{
  public:
	InternationalOrganizationManager() = default;

	void loadOrganizations(std::istream& theStream);
	void linkCountries(const CountryManager& countryManager);

	[[nodiscard]] const auto& getOrganizations() const { return organizations; }
	[[nodiscard]] std::shared_ptr<InternationalOrganization> getOrganization(const std::string& type) const; // the first one of this type
	[[nodiscard]] std::vector<std::shared_ptr<InternationalOrganization>> getOrganizations(const std::string& type) const;

  private:
	void registerKeys();
	static std::string determineUnionLeader(const InternationalOrganization& theUnion, const CountryManager& countryManager);

	parser databaseParser;

	std::map<int, std::shared_ptr<InternationalOrganization>> organizations;
};
} // namespace EU5

#endif // EU5_INTERNATIONAL_ORGANIZATION_MANAGER_H
