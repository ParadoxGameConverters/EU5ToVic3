#ifndef OUT_STRATEGIES_H
#define OUT_STRATEGIES_H
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outStrategies(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportStrategies(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

} // namespace OUT

#endif // OUT_STRATEGIES_H
