#ifndef EU5_POP_MANAGER_H
#define EU5_POP_MANAGER_H
#include "Parser.h"
#include "ProvinceManager/EU5Pop.h"
#include <map>
#include <set>

/* EU5 pops live in population={ database={ 0={...} 1={...} } }, a few hundred thousand of them in a running game. Locations know
 * which pops are theirs; pops don't know where they live. So this is just a warehouse the linker pulls from, after we teach the pops
 * their culture and religion names.
 */

namespace EU5
{
class CultureManager;
class ReligionManager;
class PopManager: commonItems::parser
{
  public:
	PopManager() = default;

	void loadPops(std::istream& theStream);
	void linkCultures(const CultureManager& cultureManager) const;
	void linkReligions(const ReligionManager& religionManager) const;

	[[nodiscard]] const auto& getPops() const { return pops; }
	[[nodiscard]] std::shared_ptr<Pop> getPop(long long theID) const;
	[[nodiscard]] bool isEmptyPop(long long theID) const { return emptyPopIDs.contains(theID); } // existed, but with size 0.
	[[nodiscard]] double getTotalSize() const;

  private:
	void registerKeys();

	parser databaseParser;

	// Keyed by pop ID, a 32-bit unsigned number (up to 4,294,967,295) that can be too big for an int, hence long long.
	std::map<long long, std::shared_ptr<Pop>> pops;
	std::set<long long> emptyPopIDs;
};
} // namespace EU5

#endif // EU5_POP_MANAGER_H
