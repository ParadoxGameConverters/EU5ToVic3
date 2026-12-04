#ifndef OUT_SECRET_GOALS_H
#define OUT_SECRET_GOALS_H
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outSecretGoals(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportSecretGoals(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

} // namespace OUT

#endif // OUT_SECRET_GOALS_H
