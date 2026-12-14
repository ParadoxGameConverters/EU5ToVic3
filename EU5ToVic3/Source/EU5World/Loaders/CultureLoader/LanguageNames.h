#ifndef EU5_LANGUAGE_NAMES_H
#define EU5_LANGUAGE_NAMES_H
#include "Parser.h"
#include <vector>

/* A name list of a language: male_names = { name_john Hans "Jean Paul" weight = { value = 8 } trigger = { ... } }.
 * The same list can appear several times with different weights and triggers. We don't care for either, and they certainly aren't names.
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
