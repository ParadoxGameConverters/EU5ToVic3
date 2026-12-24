#ifndef OUT_CHARACTERS_H
#define OUT_CHARACTERS_H
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outCharacter(std::ostream& output, const V3::Character& character);

void exportCharacters(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);

} // namespace OUT

#endif // OUT_CHARACTERS_H
