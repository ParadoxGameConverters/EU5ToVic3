#ifndef COA_SUBSTITUTION_MAPPER_H
#define COA_SUBSTITUTION_MAPPER_H
#include "CoASubstitutionMapping.h"
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <string>

/* EU5 draws its coats of arms with some 4000 textures, Vic3 has about a thousand. We never ship EU5's own pictures in the mod (Ivo's rule:
 * not ours to hand around, and 120 MB a conversion), so every EU5 pattern or emblem Vic3 lacks gets one of Vic3's to stand in for it.
 * configurables/coa_substitutions.txt has a section per texture kind - colored_emblems, textured_emblems, patterns - and a link per
 * stand-in. First link that names an EU5 texture wins, kinds never mix. Whether the stand-in exists in Vic3 is FlagCrafter's worry. */

namespace mappers
{
class CoASubstitutionMapper: commonItems::parser
{
  public:
	CoASubstitutionMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	// folder is colored_emblems, textured_emblems or patterns.
	[[nodiscard]] std::optional<std::string> getVic3Texture(const std::string& folder, const std::string& eu5Texture) const;
	[[nodiscard]] size_t getSubstitutionCount() const;

  private:
	void registerKeys();

	parser sectionParser;
	std::string currentFolder;																 // the section being parsed.
	std::map<std::string, std::map<std::string, std::string>> substitutions; // folder -> eu5 texture -> vic3 texture
};
} // namespace mappers

#endif // COA_SUBSTITUTION_MAPPER_H
