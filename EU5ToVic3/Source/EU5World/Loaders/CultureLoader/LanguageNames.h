#ifndef EU5_LANGUAGE_NAMES_H
#define EU5_LANGUAGE_NAMES_H
#include "Parser.h"
#include <vector>

/* A name list of a language. Names come bare or quoted, even in one list - abenakian_language in 00_canada.txt has
 *		female_names = { Kisos Maliazonis Azonis Malgelit "O'zalik" "O'nias" Sallot Sopi ... }
 * and we take both, without the quotes. A name with a space would need them; vanilla has none.
 * The same list can appear several times with different weights and triggers (weight = { value = 8 } trigger = { ... }). We don't care
 * for either, and they certainly aren't names.
 */

namespace EU5
{
class LanguageNames: commonItems::parser
{
  public:
	explicit LanguageNames(std::istream& theStream);

	[[nodiscard]] const auto& getNames() const { return names; }

  private:
	void registerKeys();

	std::vector<std::string> names;
};
} // namespace EU5

#endif // EU5_LANGUAGE_NAMES_H
