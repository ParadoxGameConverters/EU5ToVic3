#ifndef DIPLOMATIC_MAPPER_H
#define DIPLOMATIC_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <vector>

/* diplomatic_map.txt: what each EU5 subject type and relation becomes in Vic3 (a subject pact, a treaty article, an embargo...), and how
 * much each of them warms the relations between the two parties. What's in ignore = { } has no Vic3 counterpart, on purpose. Also which
 * subject type an overlord of each kind gets instead, which treaty article outranks which, and what a subject of a type has to give up.
 * See the file itself for details.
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
	[[nodiscard]] std::string fitSubjectType(const std::string& type, bool unrecognizedOverlord) const;
	[[nodiscard]] int getArticleStrength(const std::string& article) const; // 0 is the strongest; unlisted ones are weaker than all listed
	[[nodiscard]] std::map<std::string, std::string> getSubjectLawSwaps(const std::string& type) const;
	[[nodiscard]] bool deletesSubjectRuler(const std::string& type) const { return subjectRulersDeleted.contains(type); }

  private:
	void registerKeys();

	commonItems::parser lawSwapParser;

	std::map<int, std::set<std::string>> relationshipBoosts;
	std::map<std::string, std::set<std::string>> agreementTypes;
	std::set<std::string> ignoredAgreements; // known to have no Vic3 counterpart
	std::map<std::string, std::string> unrecognizedOverlordTypes;
	std::map<std::string, std::string> otherOverlordTypes;
	std::vector<std::string> articleStrength; // strongest first
	std::map<std::string, std::map<std::string, std::string>> subjectLawSwaps;
	std::set<std::string> subjectRulersDeleted;
};
} // namespace mappers

#endif // DIPLOMATIC_MAPPER_H
