#ifndef EU5_COUNTRY_H
#define EU5_COUNTRY_H
#include <map>
#include <set>
#include <string>

/* Minimal EU5 country stub. It carries only what the V3 clay and pop pipeline needs right now: a tag and ID to match against
 * locations, names, flags and reforms for country_mappings.txt, and primary culture and religion as a fallback for pops with
 * garbage demographics.
 *
 * TODO: EU5 - flesh this out from the save once we have one (government, laws, estates, rank, subjects, capital, colors...).
 */

namespace EU5
{
class Country
{
  public:
	Country() = default;
	Country(std::string theTag, int theID);

	[[nodiscard]] const auto& getTag() const { return tag; }
	[[nodiscard]] auto getID() const { return countryID; }
	[[nodiscard]] std::string getName(const std::string& language) const;
	[[nodiscard]] const auto& getFlags() const { return flags; }
	[[nodiscard]] const auto& getReforms() const { return reforms; }
	[[nodiscard]] const auto& getPrimaryCulture() const { return primaryCulture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }

	void setTag(const std::string& theTag) { tag = theTag; }
	void setID(const int theID) { countryID = theID; }
	void setLocalizationName(const std::string& language, const std::string& name) { namesByLanguage[language] = name; }
	void addFlag(const std::string& flag) { flags.emplace(flag); }
	void addReform(const std::string& reform) { reforms.emplace(reform); }
	void setPrimaryCulture(const std::string& theCulture) { primaryCulture = theCulture; }
	void setReligion(const std::string& theReligion) { religion = theReligion; }

  private:
	std::string tag;
	int countryID = 0;
	std::map<std::string, std::string> namesByLanguage; // language, name
	std::set<std::string> flags;
	std::set<std::string> reforms;
	std::string primaryCulture;
	std::string religion;
};
} // namespace EU5

#endif // EU5_COUNTRY_H
