#ifndef POWER_BLOC_PRINCIPLE_LOADER_H
#define POWER_BLOC_PRINCIPLE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <optional>

/* Vic3's power bloc principle groups (common/power_bloc_principle_groups). A bloc starts with the first level of the first group that is
 * primary for its identity (primary_for_identity). 1.15 has two for each: vassalization and exploit members for sovereign empires...
 */

namespace V3
{
class PowerBlocPrincipleLoader: commonItems::parser
{
  public:
	PowerBlocPrincipleLoader() = default;
	void loadPrincipleGroups(const commonItems::ModFilesystem& modFS);
	void loadPrincipleGroups(std::istream& theStream);

	[[nodiscard]] const auto& getPrimaryPrinciples() const { return primaryPrinciples; }
	[[nodiscard]] std::optional<std::string> getPrimaryPrinciple(const std::string& identity) const;

  private:
	void registerKeys();

	commonItems::parser groupParser;
	std::string groupIdentity;
	std::vector<std::string> groupLevels;
	std::map<std::string, std::string> primaryPrinciples; // identity -> the first level of its primary group
};
} // namespace V3

#endif // POWER_BLOC_PRINCIPLE_LOADER_H
