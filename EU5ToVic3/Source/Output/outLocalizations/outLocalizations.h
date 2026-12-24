#ifndef OUT_LOCALIZATIONS_H
#define OUT_LOCALIZATIONS_H
#include "LocalizationManager/LocalizationManager.h"
#include "PoliticalManager/Diplomacy/PowerBloc.h"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace OUT
{
void outLocs(std::ostream& output, const std::map<std::string, std::string>& locs);
void outPowerBlocLocs(std::ostream& output, const std::string& language, const std::vector<V3::PowerBloc>& powerBlocs);
void outColonialRenameLocs(std::ostream& output, const std::map<std::string, std::string>& colonialRenames);

void exportLocs(const std::filesystem::path& outputName, const V3::LocalizationManager& localizationManager);
void exportPowerBlocLocs(const std::filesystem::path& outputName, const std::vector<V3::PowerBloc>& powerBlocs);
void exportColonialRenameLocs(const std::filesystem::path& outputName, const std::map<std::string, std::string>& colonialRenames);

} // namespace OUT

#endif // OUT_LOCALIZATIONS_H
