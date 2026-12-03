#ifndef EU5_POP_MANAGER_H
#define EU5_POP_MANAGER_H
#include "Parser.h"
#include "ProvinceManager/EU5Pop.h"
#include <map>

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
	[[nodiscard]] double getTotalSize() const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<long long, std::shared_ptr<Pop>> pops; // Pop IDs carry a generation in their high byte and outgrow int in long games.
};
} // namespace EU5

#endif // EU5_POP_MANAGER_H
