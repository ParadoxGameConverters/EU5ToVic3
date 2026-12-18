#ifndef CASUS_BELLI_MAPPER_H
#define CASUS_BELLI_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>

/* casus_belli_map.txt: which Vic3 diplomatic play an EU5 war turns into, by the casus belli of its war goal
 * (cb_conquer_province -> dp_conquer_state). The first link naming a casus belli wins. The fallback is the play for wars whose play
 * won't do, or whose casus belli isn't listed.
 */

namespace mappers
{
class CasusBelliMapper: commonItems::parser
{
  public:
	CasusBelliMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getDiplomaticPlay(const std::string& casusBelli) const;
	[[nodiscard]] const auto& getFallback() const { return fallback; }

  private:
	void registerKeys();

	std::map<std::string, std::string> casusBelliToPlay;
	std::string fallback;
};
} // namespace mappers

#endif // CASUS_BELLI_MAPPER_H
