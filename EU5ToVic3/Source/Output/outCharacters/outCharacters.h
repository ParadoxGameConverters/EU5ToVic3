#ifndef OUT_CHARACTERS_H
#define OUT_CHARACTERS_H
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace OUT
{
void outCharacter(std::ostream& output, const V3::Character& character);
void outCharacterLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs);

void exportCharacters(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries);
void exportCharacterLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs);

} // namespace OUT

#endif // OUT_CHARACTERS_H
