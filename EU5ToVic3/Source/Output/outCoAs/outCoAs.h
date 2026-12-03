#ifndef OUT_COAS_H
#define OUT_COAS_H
#include "FlagCrafter/CoatOfArms.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <string>

/* Our coats of arms (common/coat_of_arms/coat_of_arms/99_converted_coas.txt) and Decentralized World's own few coats for its tribes.
 * No textures: our coats draw only with Vic3's own.
 */

namespace OUT
{
void outCoatsOfArms(std::ostream& output, const std::map<std::string, V3::CoatOfArms>& coatsOfArms);

void exportCoAs(const std::filesystem::path& outputName, const std::map<std::string, V3::CoatOfArms>& coatsOfArms);
} // namespace OUT

#endif // OUT_COAS_H
