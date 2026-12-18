#ifndef EU5_RELIGION_LOADER_H
#define EU5_RELIGION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include "Religion.h"
#include <map>
#include <memory>

/* Unlike EU4, EU5 religions aren't nested in their groups. Religions live flat in in_game/common/religions and point to a group
 * with group = christian, and groups live separately in in_game/common/religion_groups.
 */

namespace EU5
{
class SaveReligion;
class ReligionLoader: commonItems::parser
{
  public:
	ReligionLoader() = default;

	void loadReligions(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory);
	void injectSaveReligions(const std::map<int, std::shared_ptr<SaveReligion>>& saveReligions);

	// These are for testing, they don't cross-verify anything.
	void loadReligions(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void loadReligionGroups(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getAllReligions() const { return religions; }
	[[nodiscard]] const auto& getReligionGroups() const { return religionGroups; }
	[[nodiscard]] bool containsReligion(const std::string& religion) const { return religions.contains(religion); }
	[[nodiscard]] std::optional<Religion> getReligion(const std::string& religion) const;
	[[nodiscard]] std::optional<std::string> getGroupForReligion(const std::string& religion) const;
	[[nodiscard]] std::set<std::string> getReligionsInGroup(const std::string& religionGroup) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void verifyReligions();

	parser religionGroupsParser;

	std::map<std::string, Religion> religions;
	std::map<std::string, ReligionGroup> religionGroups;
};
} // namespace EU5

#endif // EU5_RELIGION_LOADER_H
