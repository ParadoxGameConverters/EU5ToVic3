#ifndef V3_GEOGRAPHIC_REGION_H
#define V3_GEOGRAPHIC_REGION_H
#include "Parser.h"
#include <set>

/* Geographic regions are Vic3's (1.9+) script-facing regions, defined in common/geographic_regions. Unlike strategic regions they
 * may overlap freely, and they're built out of whole strategic regions (sr:region_x), individual states, or both.
 *
 * When Paradox trimmed strategic regions down to a handful of big ones, they preserved the old ones as geographic regions with
 * an _old suffix (geographic_region_france_old), so this is also where the "classic" regions our configurables speak of live now.
 *
 * We read the declarations here, while ClayManager resolves sr: references and states into the actual state list. */

namespace V3
{
class State;
class GeographicRegion: commonItems::parser
{
  public:
	GeographicRegion() = default;
	explicit GeographicRegion(std::istream& theStream, std::string theName);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getShortKey() const { return shortKey; }
	[[nodiscard]] const auto& getStrategicRegions() const { return strategicRegions; }
	[[nodiscard]] const auto& getStateRegions() const { return stateRegions; }

	// Filled by ClayManager once strategic regions and states are known.
	[[nodiscard]] const auto& getStates() const { return states; }
	[[nodiscard]] bool containsState(const std::string& state) const { return states.contains(state); }
	void replaceStates(const std::map<std::string, std::shared_ptr<State>>& theStates) { states = theStates; }

  private:
	void registerKeys();

	std::string name;
	std::string shortKey;						 // script key, geographic_region_france has "france", but some differ (north_sea_old).
	std::set<std::string> strategicRegions; // as declared, sans the sr: prefix.
	std::set<std::string> stateRegions;		 // as declared.

	std::map<std::string, std::shared_ptr<State>> states; // resolved union of the two above.
};
} // namespace V3
#endif // V3_GEOGRAPHIC_REGION_H
