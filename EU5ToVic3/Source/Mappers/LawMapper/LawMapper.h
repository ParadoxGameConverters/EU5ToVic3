#ifndef LAW_MAPPER_H
#define LAW_MAPPER_H
#include "LawMapping.h"
#include "Loaders/LawLoader/Law.h"
#include "Parser.h"
#include <filesystem>

namespace V3
{
class Country;
}
namespace mappers
{
typedef std::map<std::string, LawMapping> Laws;
class LawMapper: commonItems::parser
{
  public:
	LawMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);
	void loadLawDefinitions(const std::map<std::string, V3::Law>& theLaws) { laws = theLaws; }

	[[nodiscard]] const auto& getLawGroups() const { return lawGroups; }
	[[nodiscard]] const auto& getGroupOrder() const { return groupOrder; } // as law_map.txt lists them: the order laws are granted in.
	[[nodiscard]] std::optional<std::string> getLiterateFallback(const std::string& lawGroup) const;
	[[nodiscard]] std::optional<std::string> getDiscrimination(const std::string& lawName) const;
	[[nodiscard]] const auto& getLaws() const { return laws; }

	[[nodiscard]] std::optional<std::string> grantLawFromGroup(const std::string& lawGroup, const V3::Country& country) const;
	[[nodiscard]] bool canGrantLaw(const std::string& lawName, const V3::Country& country) const;

  private:
	void registerKeys();

	void scoreLaws(const Laws& groupLaws,
		 const V3::Country& country,
		 std::map<std::string, std::pair<double, double>>& lawScores,
		 std::set<std::string>& nonBlockedLaws) const;
	[[nodiscard]] bool isLawBlocked(const std::string& lawName, const std::set<std::string>& existingLaws, const std::set<std::string>& existingTechs) const;
	[[nodiscard]] bool isBlockedByExistingLaws(const std::string& lawName, const V3::Law& law, const std::set<std::string>& existingLaws) const;
	[[nodiscard]] bool requirementsMet(const V3::Law& law, const std::set<std::string>& existingLaws, const std::set<std::string>& existingTechs) const;
	[[nodiscard]] static bool holdsAnyOf(const std::set<std::string>& held, const std::set<std::string>& required);
	[[nodiscard]] static bool isLawVisible(const LawMapping& lawMapping, const V3::Country& country);
	[[nodiscard]] std::optional<std::string> pickCheapestLaw(const std::set<std::string>& nonBlockedLaws) const;

	std::map<std::string, Laws> lawGroups;
	std::vector<std::string> groupOrder;
	std::set<std::string> coastalOnlyGroups;
	std::map<std::string, std::string> groupSocialHierarchies;
	std::map<std::string, std::string> literateFallbacks;
	std::map<std::string, V3::Law> laws;
};
} // namespace mappers

#endif // LAW_MAPPER_H