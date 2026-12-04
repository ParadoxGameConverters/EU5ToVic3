#ifndef OUT_RELIGIONS_H
#define OUT_RELIGIONS_H
#include "ReligionMapper/ReligionDefinitionLoader/ReligionDef.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <string>

namespace OUT
{
void outReligion(std::ostream& output, const mappers::ReligionDef& religion);
void outReligionStaticModifiers(std::ostream& output, const mappers::ReligionDef& religion);
void outReligionModifierTypeDefs(std::ostream& output, const mappers::ReligionDef& religion);
void exportReligions(const std::filesystem::path& outputName, const std::map<std::string, mappers::ReligionDef>& religions);

} // namespace OUT

#endif // OUT_RELIGIONS_H
