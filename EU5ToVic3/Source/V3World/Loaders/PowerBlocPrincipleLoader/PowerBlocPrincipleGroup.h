#ifndef POWER_BLOC_PRINCIPLE_GROUP_H
#define POWER_BLOC_PRINCIPLE_GROUP_H
#include "Parser.h"

/* One of Vic3's power bloc principle groups (common/power_bloc_principle_groups): the identity it is primary for, if any, and its
 * levels, lowest first.
 */

namespace V3
{
class PowerBlocPrincipleGroup: commonItems::parser
{
  public:
	PowerBlocPrincipleGroup() = default;
	explicit PowerBlocPrincipleGroup(std::istream& theStream);

	[[nodiscard]] const auto& getPrimaryIdentity() const { return primaryIdentity; }
	[[nodiscard]] const auto& getLevels() const { return levels; }

  private:
	void registerKeys();

	std::string primaryIdentity;
	std::vector<std::string> levels;
};
} // namespace V3

#endif // POWER_BLOC_PRINCIPLE_GROUP_H
