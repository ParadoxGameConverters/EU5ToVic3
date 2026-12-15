#ifndef DIPLOMATIC_MAPPER_H
#define DIPLOMATIC_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <set>

/* diplomatic_map.txt: what each EU5 subject type and relation becomes in Vic3 (a subject pact, a treaty article, an embargo...), and how
 * much each of them warms the relations between the two parties. What's in ignore = { } has no Vic3 counterpart, on purpose. See the file itself for details.
 */

namespace mappers
{
class DiplomaticMapper: commonItems::parser
{
  public:
	DiplomaticMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getAgreementType(const std::string& agreement) const;
	[[nodiscard]] int getRelationshipBoost(const std::string& agreement) const;
	[[nodiscard]] bool isKnown(const std::string& agreement) const; // given a type, a boost or left out on purpose

  private:
	void registerKeys();

	std::map<int, std::set<std::string>> relationshipBoosts;
	std::map<std::string, std::set<std::string>> agreementTypes;
	std::set<std::string> ignoredAgreements; // known to have no Vic3 counterpart
};
} // namespace mappers

#endif // DIPLOMATIC_MAPPER_H
