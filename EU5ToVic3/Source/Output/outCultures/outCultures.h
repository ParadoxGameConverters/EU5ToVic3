#ifndef OUT_CULTURES_H
#define OUT_CULTURES_H
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <string>

namespace OUT
{
void outCulture(std::ostream& output, const mappers::CultureDef& culture);
void outCultureStaticModifiers(std::ostream& output, const mappers::CultureDef& culture);
void outCultureModifierTypeDefs(std::ostream& output, const mappers::CultureDef& culture);
void exportCultures(const std::filesystem::path& outputName, const std::map<std::string, mappers::CultureDef>& cultures);

} // namespace OUT

#endif // OUT_CULTURES_H
