#ifndef EU5_RELIGION_MANAGER_H
#define EU5_RELIGION_MANAGER_H
#include "Parser.h"
#include "SaveReligion.h"
#include <map>

/* Runtime religion database from the save. Maps save IDs to religion names, and knows which of those come from mods that are missing. */

namespace EU5
{
class ReligionLoader;
class ReligionManager: commonItems::parser
{
  public:
	ReligionManager() = default;

	void loadReligions(std::istream& theStream);
	void flagReligionsFromMissingMods(const ReligionLoader& religionLoader) const;

	[[nodiscard]] const auto& getReligions() const { return religions; }
	[[nodiscard]] std::shared_ptr<SaveReligion> getReligion(int theID) const;
	[[nodiscard]] std::optional<std::string> getReligionName(int theID) const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<int, std::shared_ptr<SaveReligion>> religions;
};
} // namespace EU5

#endif // EU5_RELIGION_MANAGER_H
