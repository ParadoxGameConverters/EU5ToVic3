#ifndef CASUS_BELLI_MAPPER_H
#define CASUS_BELLI_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <set>

/* casus_belli_map.txt: which Vic3 diplomatic play an EU5 war turns into, by the casus belli of its war goal
 * (cb_conquer_province -> dp_conquer_state). The first link naming a casus belli wins. The fallback is the play for wars whose play
 * won't do, or whose casus belli isn't listed. Also the play for revolts, and what the plays ask of their sides. See the file.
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
	[[nodiscard]] const auto& getRevoltPlay() const { return revoltPlay; }
	[[nodiscard]] bool isSubjectPlay(const std::string& play) const { return subjectPlays.contains(play); }
	[[nodiscard]] bool isOverlordPlay(const std::string& play) const { return overlordPlays.contains(play); }
	[[nodiscard]] bool isSubjugationPlay(const std::string& play) const { return subjugationPlays.contains(play); }
	[[nodiscard]] std::string fitToInitiator(const std::string& play, bool unrecognizedInitiator) const;
	[[nodiscard]] std::optional<std::string> getClaimedCapitalPlay(const std::string& play) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> casusBelliToPlay;
	std::string fallback;
	std::string revoltPlay;
	std::set<std::string> subjectPlays;
	std::set<std::string> overlordPlays;
	std::set<std::string> subjugationPlays;
	std::map<std::string, std::string> unrecognizedInitiatorPlays;
	std::map<std::string, std::string> otherInitiatorPlays;
	std::map<std::string, std::string> claimedCapitalPlays;
};
} // namespace mappers

#endif // CASUS_BELLI_MAPPER_H
