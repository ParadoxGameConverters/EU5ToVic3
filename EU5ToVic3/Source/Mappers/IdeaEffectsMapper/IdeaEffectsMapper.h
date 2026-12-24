#ifndef IDEA_EFFECTS_MAPPER_H
#define IDEA_EFFECTS_MAPPER_H
#include "IdeaEffect.h"
#include "IdeaEffectsMapping.h"
#include "Parser.h"
#include <filesystem>

namespace mappers
{
class IdeaEffectsMapper: commonItems::parser
{
  public:
	IdeaEffectsMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] IdeaEffect getEffectForIdeas(const std::set<std::string>& ideas) const;

  private:
	void registerKeys();

	std::map<std::string, IdeaEffectsMapping> ideaEffects; // idea->effect
};
} // namespace mappers

#endif // IDEA_EFFECTS_MAPPER_H
