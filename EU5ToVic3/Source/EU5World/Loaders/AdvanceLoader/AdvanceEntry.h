#ifndef EU5_ADVANCE_ENTRY_H
#define EU5_ADVANCE_ENTRY_H
#include "Parser.h"
#include <map>
#include <optional>

/* An advance as in_game/common/advances has it:
 *		pikemen_advance = { age = age_2_renaissance unlock_unit = a_pikemen army_morale = 0.05 ... }
 *		admin_choice = { age = age_6_revolutions for = adm ... }
 * Few say whom they're "for". For the others every key that smells of war or of the economy is a vote, and the votes decide.
 */

namespace EU5
{
class AdvanceEntry: commonItems::parser
{
  public:
	explicit AdvanceEntry(std::istream& theStream);

	using commonItems::parser::foundScalar; // Was it a lone value (@x = 5) where the block should be?

	[[nodiscard]] auto getAge() const { return age; }
	[[nodiscard]] std::string getCategory() const;

  private:
	void registerKeys();
	[[nodiscard]] static std::optional<std::string> categorizeKey(const std::string& key);
	[[nodiscard]] static int parseAge(const std::string& ageName);

	int age = 1;
	std::string declaredCategory;
	std::map<std::string, int> votes; // mil or dip -> how many of the advance's keys are military or economic (see categorizeKey)
};
} // namespace EU5

#endif // EU5_ADVANCE_ENTRY_H
