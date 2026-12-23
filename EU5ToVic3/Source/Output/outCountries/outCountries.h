#ifndef OUT_COUNTRIES_H
#define OUT_COUNTRIES_H
#include "Loaders/MajorFormablesLoader/MajorFormablesEntry.h"
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outCommonCountry(std::ostream& output, const V3::Country& country);
void outHistoryCountry(std::ostream& output, const V3::Country& country);
void outHistoryPopulation(std::ostream& output, const V3::Country& country);
void outHistoryTreasury(std::ostream& output, const V3::Country& country);
void outStartingLiteracy(std::ostream& output, const V3::Country& country);

void exportCommonCountries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportHistoryCountries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportHistoryPopulations(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportHistoryTreasuries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportStartingLiteracies(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

void outReleasableCountry(std::ostream& output, const V3::Country& country);
void exportReleasables(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

void outMajorFormable(std::ostream& output, const std::string& tag, const V3::MajorFormablesEntry& formable);
void exportMajorFormables(const std::filesystem::path& outputName, const std::map<std::string, V3::MajorFormablesEntry>& formables);

void outColonialRenameDecision(std::ostream& output, const std::string& tag, const std::string& colonialTag);
void exportColonialRenameDecisions(const std::filesystem::path& outputName, const std::map<std::string, std::string>& colonialRenames);

} // namespace OUT

#endif // OUT_COUNTRIES_H
