#ifndef POLITICAL_DEFINES_LOADER_H
#define POLITICAL_DEFINES_LOADER_H
#include "Parser.h"
#include <set>

/* political_defines.txt: the numbers the political side of the conversion goes by. The defaults are the file's values, so that a
 * missing key changes nothing.
 */

namespace V3
{
class PoliticalDefinesLoader: commonItems::parser
{
  public:
	PoliticalDefinesLoader() = default;

	void loadPoliticalDefines(const std::filesystem::path& filePath);
	void loadPoliticalDefines(std::istream& theStream);

	[[nodiscard]] const auto& getLeadingPackShare() const { return leadingPackShare; }
	[[nodiscard]] const auto& getLiterateCountry() const { return literateCountry; }
	[[nodiscard]] const auto& getSchoolsInstitution() const { return schoolsInstitution; }
	[[nodiscard]] const auto& getTreatyBindingYears() const { return treatyBindingYears; }
	[[nodiscard]] const auto& getDefaultLibertyDesire() const { return defaultLibertyDesire; }
	[[nodiscard]] const auto& getReleasableStateShare() const { return releasableStateShare; }
	[[nodiscard]] const auto& getOldWorldRegion() const { return oldWorldRegion; }
	[[nodiscard]] const auto& getFranchiseLaws() const { return franchiseLaws; }
	[[nodiscard]] const auto& getElectingParliamentCultures() const { return electingParliamentCultures; }

  private:
	void registerKeys();

	double leadingPackShare = 0.1;
	double literateCountry = 0.15;
	std::string schoolsInstitution = "institution_schools";
	int treatyBindingYears = 5;
	double defaultLibertyDesire = 50;
	double releasableStateShare = 0.6;
	std::string oldWorldRegion = "geographic_region_old_world";
	std::set<std::string> franchiseLaws =
		 {"law_census_voting", "law_labour_suffrage", "law_landed_voting", "law_single_party_state", "law_universal_suffrage", "law_wealth_voting"};
	std::set<std::string> electingParliamentCultures = {"yankee", "dixie", "afro_american", "cajun"};
};
} // namespace V3

#endif // POLITICAL_DEFINES_LOADER_H
