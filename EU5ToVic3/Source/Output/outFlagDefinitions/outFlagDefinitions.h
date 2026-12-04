#ifndef OUT_FLAG_DEFINITIONS_H
#define OUT_FLAG_DEFINITIONS_H
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

/* A flag definition list for every country that doesn't keep a vanilla one (common/flag_definitions/99_converted_flag_definitions.txt).
 * As EU4ToVic3: the default flag lets overlords put a canton on it and gives subjects its own, government variants trump it on Vic3's
 * government triggers.
 */

namespace OUT
{
void outFlagDefinitions(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

void exportFlagDefinitions(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
} // namespace OUT

#endif // OUT_FLAG_DEFINITIONS_H
