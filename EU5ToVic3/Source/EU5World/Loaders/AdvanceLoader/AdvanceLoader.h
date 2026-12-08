#ifndef EU5_ADVANCE_LOADER_H
#define EU5_ADVANCE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>

/* EU5 has no adm/dip/mil tech levels. It has advances instead (in_game/common/advances), several thousand of them, each belonging to an
 * age (traditions, renaissance, discovery, reformation, absolutism, revolutions). A few of them say outright who they're "for" (adm, dip,
 * mil). For all others we guess by what they do: unlocking units, levies, forts and boosting armies and navies is military (mil),
 * unlocking buildings and production methods, trade, goods and building things is production (dip, as EU4ToVic3 fed production from
 * diplomatic tech), and everything else - laws, estates, culture, religion, government - is society (adm).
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

	void loadAdvances(const commonItems::ModFilesystem& modFS);
	void loadAdvances(std::istream& theStream);

	[[nodiscard]] const auto& getAdvances() const { return advances; }
	[[nodiscard]] std::optional<Advance> getAdvance(const std::string& name) const;

  private:
	[[nodiscard]] static std::optional<std::string> categorizeKey(const std::string& key);
	[[nodiscard]] static int parseAge(const std::string& ageName);
	void registerKeys();

	std::map<std::string, Advance> advances;
};
} // namespace EU5

#endif // EU5_ADVANCE_LOADER_H
