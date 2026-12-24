#ifndef OUT_DIPLOMACY_H
#define OUT_DIPLOMACY_H
#include "PoliticalManager/PoliticalManager.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <set>
#include <string>
#include <vector>

/* Everything diplomatic, as Vic3 1.15 wants it:
 *	common/history/diplomacy	subjects (with liberty desire), embargoes, relations, rivalries and truces (create_bidirectional_truce)
 *	common/history/treaties		alliances, defensive pacts, guarantees, military access
 *	common/history/power_blocs	power blocs, the HRE among them
 *	common/history/diplomatic_plays	wars
 * Everyone named in here has land, PoliticalManager saw to that. We still guard the scopes, as having land today doesn't mean being alive at
 * game start.
 */

namespace OUT
{
void outSubjects(std::ostream& output, const std::vector<V3::Agreement>& agreements, const std::set<std::string>& subjectTypes);
void outEmbargoes(std::ostream& output, const std::vector<V3::Agreement>& agreements);
void outRelations(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void outRivals(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void outTruces(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void outTreaties(std::ostream& output, const std::vector<V3::Treaty>& treaties);
void outPowerBlocs(std::ostream& output, const std::vector<V3::PowerBloc>& powerBlocs);
void outDiplomaticPlays(std::ostream& output, const std::vector<V3::DiplomaticPlay>& diplomaticPlays);

void exportDiplomacy(const std::filesystem::path& outputName, const V3::PoliticalManager& politicalManager);
} // namespace OUT

#endif // OUT_DIPLOMACY_H
