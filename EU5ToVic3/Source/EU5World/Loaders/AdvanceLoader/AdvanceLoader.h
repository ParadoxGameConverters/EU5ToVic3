#ifndef EU5_ADVANCE_LOADER_H
#define EU5_ADVANCE_LOADER_H
#include "AdvanceCategoryMapper/AdvanceCategoryMapper.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>

/* EU5 has no adm/dip/mil tech levels. It has advances instead (in_game/common/advances), several thousand of them, each belonging to an
 * age (traditions, renaissance, discovery, reformation, absolutism, revolutions). A few of them say outright who they're "for" (adm, dip,
 * mil). All others go by what they do: configurables/advance_categories.txt sorts their keys into military (mil), production (dip,
 * which TechValues counts towards production techs) and society (adm), and each key is a vote. Keys it doesn't list are reported.
 *
 * An advance weighs as much as the number of its age: an age 1 advance is worth 1, an age 6 advance 6. A country deep into the age of
 * revolutions is ahead of one that researched every last traditions advance there is.
 */

namespace EU5
{
struct Advance
{
	std::string name;
	int age = 1;						// 1 (traditions) to 6 (revolutions)
	std::string category = "adm"; // adm, dip or mil
};

class AdvanceLoader: commonItems::parser
{
  public:
	AdvanceLoader() = default;

	void loadAdvances(const commonItems::ModFilesystem& modFS, const mappers::AdvanceCategoryMapper& categoryMapper);
	void loadAdvances(std::istream& theStream, const mappers::AdvanceCategoryMapper& categoryMapper);

	[[nodiscard]] const auto& getAdvances() const { return advances; }
	[[nodiscard]] std::optional<Advance> getAdvance(const std::string& name) const;
	[[nodiscard]] const auto& getUnknownKeys() const { return unknownKeys; } // keys advance_categories.txt doesn't list

  private:
	void registerKeys(const mappers::AdvanceCategoryMapper& categoryMapper);
	void reportUnknownKeys() const;

	std::map<std::string, Advance> advances;
	std::set<std::string> unknownKeys;
};
} // namespace EU5

#endif // EU5_ADVANCE_LOADER_H
