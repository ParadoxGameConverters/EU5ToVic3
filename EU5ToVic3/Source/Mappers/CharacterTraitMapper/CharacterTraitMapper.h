#ifndef CHARACTER_TRAIT_MAPPER_H
#define CHARACTER_TRAIT_MAPPER_H
#include "Parser.h"
#include "SkillMapping.h"
#include <filesystem>

namespace EU5
{
class Character;
}
namespace mappers
{
class CharacterTraitMapper: commonItems::parser
{
  public:
	CharacterTraitMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getPersonality(const std::string& eu5Trait) const;
	[[nodiscard]] std::optional<std::string> getCondition(const std::string& eu5Trait) const;
	[[nodiscard]] std::optional<std::string> getSkill(const std::string& eu5Trait) const;
	[[nodiscard]] std::set<std::string> getSkillTraits(const EU5::Character& eu5Character, bool asCommander = true) const; // a ruler leading troops is a ruler.
	[[nodiscard]] std::string getGratisIncompetency(int seed) const;
	[[nodiscard]] std::string getGratisVeterancy(int seed) const;
	[[nodiscard]] std::string getGratisAgeism(int seed) const;
	[[nodiscard]] std::string getGratisDisorder(int seed) const;

  private:
	void registerKeys();
	[[nodiscard]] std::optional<std::string> matchLeaderSkill(const std::string& leaderType, const std::vector<int>& theSkills) const;
	[[nodiscard]] static std::string pickBySeed(const std::set<std::string>& traits, int seed);


	std::map<std::string, std::string> personalities;
	std::map<std::string, std::string> conditions;
	std::map<std::string, std::string> skills;
	std::map<std::string, std::string> global;
	std::vector<SkillMapping> admirals;
	std::vector<SkillMapping> generals;
	std::vector<SkillMapping> rulers;
	std::set<std::string> incompetencies;
	std::set<std::string> veterancies;
	std::set<std::string> ageisms;
	std::set<std::string> disorders;
};
} // namespace mappers

#endif // CHARACTER_TRAIT_MAPPER_H