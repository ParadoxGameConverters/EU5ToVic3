#ifndef OUT_COAS_H
#define OUT_COAS_H
#include "FlagCrafter/CoatOfArms.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <string>

/* Our coats of arms (common/coat_of_arms/coat_of_arms/99_converted_coas.txt) and Decentralized World's own few coats for its tribes.
 * EU5 textures our coats draw with that Vic3 lacks come along from the user's EU5 installation, into gfx/coat_of_arms.
 */

namespace OUT
{
void outCoatsOfArms(std::ostream& output, const std::map<std::string, V3::CoatOfArms>& coatsOfArms);

void exportCoAs(const std::filesystem::path& outputName, const std::map<std::string, V3::CoatOfArms>& coatsOfArms);
void exportEU5Textures(const std::filesystem::path& outputName, const std::map<std::string, std::map<std::string, std::filesystem::path>>& textures);
} // namespace OUT

#endif // OUT_COAS_H
