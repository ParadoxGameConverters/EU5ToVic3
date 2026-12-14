#ifndef EU5_CHARACTER_ROLE_H
#define EU5_CHARACTER_ROLE_H
#include "Parser.h"

/* One of the roles a character has held, from roles={ { type=ADMIRAL start=1810.10.9 end=1820.8.20 days=3606 } { type=GENERAL start=1820.12.18 } }.
 * Only a role without an end is held today.
 */

namespace EU5
{
class CharacterRole: commonItems::parser
{
  public:
	explicit CharacterRole(std::istream& theStream);

	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] auto hasEnded() const { return ended; }

  private:
	void registerKeys();

	std::string type;
	bool ended = false; // The role has an end date, so the character no longer holds it.
};
} // namespace EU5

#endif // EU5_CHARACTER_ROLE_H
