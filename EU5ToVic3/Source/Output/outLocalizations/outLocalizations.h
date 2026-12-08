#ifndef OUT_LOCALIZATIONS_H
#define OUT_LOCALIZATIONS_H
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/Diplomacy/PowerBloc.h"
#include "ReligionMapper/ReligionDefinitionLoader/ReligionDef.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <set>
#include <string>
#include <vector>

namespace OUT
{
// Everything Vic3 1.15 speaks. Not really worth the trouble to put in a config file.
const std::set<std::string> knownVic3Localizations =
	 {"braz_por", "english", "french", "german", "japanese", "korean", "polish", "russian", "simp_chinese", "spanish", "turkish"};

void outCountryLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs);
void outReligionLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const V3::LocalizationLoader& knownLocs);
void outCultureLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const V3::LocalizationLoader& knownLocs);
void outPowerBlocLocs(std::ostream& output, const std::string& language, const std::vector<V3::PowerBloc>& powerBlocs);
void outColonialRenameLocs(std::ostream& output, const std::map<std::string, std::string>& colonialRenames);

void exportCountryNamesAdjectivesAndFlavor(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs);
void exportReligionLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const V3::LocalizationLoader& knownLocs);
void exportCultureLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const V3::LocalizationLoader& knownLocs);
void exportPowerBlocLocs(const std::filesystem::path& outputName, const std::vector<V3::PowerBloc>& powerBlocs);
void exportColonialRenameLocs(const std::filesystem::path& outputName, const std::map<std::string, std::string>& colonialRenames);

} // namespace OUT

#endif // OUT_LOCALIZATIONS_H
