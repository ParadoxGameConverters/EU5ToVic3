#ifndef MAJOR_FORMABLES_ENTRY_H
#define MAJOR_FORMABLES_ENTRY_H
#include "Parser.h"
#include <set>

/* One block of common/country_formation. We keep it as text and touch only two things: the territory (geographic_region,
 * use_culture_states or states) and the cultures the possible block asks for. Everything else goes back out as it came in.
 */

namespace V3
{
class MajorFormablesEntry: commonItems::parser
{
  public:
	MajorFormablesEntry() = default;
	explicit MajorFormablesEntry(std::istream& theStream);

	[[nodiscard]] const auto& getStanzas() const { return stanzas; }	 // "key = value", in order, territory and possible excluded.
	[[nodiscard]] const auto& getPossible() const { return possible; } // "= { ... }"
	[[nodiscard]] auto isMajor() const { return major; }
	[[nodiscard]] const auto& getGeographicRegion() const { return geographicRegion; }
	[[nodiscard]] auto usesCultureStates() const { return useCultureStates; }
	[[nodiscard]] const auto& getStates() const { return states; }
	[[nodiscard]] const auto& getAddedCultures() const { return addedCultures; }

	void setStates(const std::set<std::string>& theStates) { states = theStates; }
	void addCulture(const std::string& culture) { addedCultures.emplace(culture); }

	// The possible block, with our added cultures next to the ones it already asks for. A possible that asks for one culture alone
	// (no OR to join) is left as it is.
	[[nodiscard]] std::string getAlteredPossible() const;

  private:
	void registerKeys();

	std::vector<std::string> stanzas;
	std::string possible;
	bool major = false;
	std::string geographicRegion;
	bool useCultureStates = false;
	std::set<std::string> states;
	std::set<std::string> addedCultures;
};
} // namespace V3
#endif // MAJOR_FORMABLES_ENTRY_H
