#ifndef EU5_ADVANCE_ENTRY_H
#define EU5_ADVANCE_ENTRY_H
#include "AdvanceCategoryMapper/AdvanceCategoryMapper.h"
#include "Parser.h"
#include <map>
#include <set>

/* An advance as in_game/common/advances has it:
 *		pikemen_advance = { age = age_2_renaissance unlock_unit = a_pikemen land_morale_modifier = 0.05 ... }
 *		admin_choice = { age = age_6_revolutions for = adm ... }
 * Few say whom they're "for". For the others each key is a vote for the category advance_categories.txt puts it in, and the most
 * votes win. Keys that are alternatives of one bonus (legitimacy, republican tradition, devotion...) vote once together.
 */

namespace EU5
{
class AdvanceEntry: commonItems::parser
{
  public:
	AdvanceEntry(std::istream& theStream, const mappers::AdvanceCategoryMapper& categoryMapper);

	using commonItems::parser::foundScalar; // Was it a lone value (@x = 5) where the block should be?

	[[nodiscard]] auto getAge() const { return age; }
	[[nodiscard]] std::string getCategory() const;
	[[nodiscard]] const auto& getUnknownKeys() const { return unknownKeys; } // keys advance_categories.txt doesn't list

  private:
	void registerKeys(const mappers::AdvanceCategoryMapper& categoryMapper);
	[[nodiscard]] static int parseAge(const std::string& ageName);
	[[nodiscard]] int getVotes(const std::string& category) const;

	int age = 1;
	std::string declaredCategory;
	std::map<std::string, int> votes;		  // mil, dip or adm -> how many of the advance's keys advance_categories.txt puts there
	std::set<std::string> votedAlternatives; // alternatives blocks that have already voted, by their first key
	std::set<std::string> unknownKeys;
};
} // namespace EU5

#endif // EU5_ADVANCE_ENTRY_H
