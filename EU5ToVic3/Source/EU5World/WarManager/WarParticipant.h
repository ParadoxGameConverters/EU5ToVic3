#ifndef EU5_WAR_PARTICIPANT_H
#define EU5_WAR_PARTICIPANT_H
#include "Parser.h"
#include <optional>

/* A country in a war's all={ } list:
 *		{ country=234 all_history={ { request={ side=Attacker ... } joined={...} } ... } status=Active }
 * The side is in the request that brought the country in, which is the first one. The 1826 and 1828 saves know four statuses:
 * Active, Left, Potential and Declined. Only Active ones, or ones with no status, count as fighting.
 */

namespace EU5
{
class WarParticipant: commonItems::parser
{
  public:
	explicit WarParticipant(std::istream& theStream);

	[[nodiscard]] const auto& getCountryID() const { return countryID; }
	[[nodiscard]] const auto& getSide() const { return side; } // Attacker or Defender
	[[nodiscard]] auto isActive() const { return status.empty() || status == "Active"; }

  private:
	void registerKeys();

	parser historyParser;
	parser requestParser;

	std::optional<int> countryID;
	std::string side;
	std::string status;
};
} // namespace EU5

#endif // EU5_WAR_PARTICIPANT_H
