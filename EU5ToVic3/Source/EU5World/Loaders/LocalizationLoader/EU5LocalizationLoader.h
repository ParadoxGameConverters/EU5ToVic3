#ifndef EU5_LOCALIZATION_LOADER_H
#define EU5_LOCALIZATION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include <map>
#include <optional>
#include <string>
#include <utility>

/* EU5 keeps localization in main_menu/localization/<language> and its subfolders, with a handful of jomini files in
 * in_game/localization. We don't trust folder names, but read the language from each file's l_language: header, same as EU4.
 * Anything in a "replace" folder overrides what was there before.
 */

namespace EU5
{
class EU5LocalizationLoader
{
  public:
	EU5LocalizationLoader() = default;

	void loadLocalizations(const commonItems::ModFilesystem& modFS);
	void loadLocalizations(std::istream& theStream);
	void loadLocalizationsWithReplace(std::istream& theStream);

	[[nodiscard]] std::optional<std::map<std::string, std::string>> getTextInEachLanguage(const std::string& key) const;
	[[nodiscard]] std::optional<std::string> getTextForKey(const std::string& key, const std::string& language) const;
	[[nodiscard]] auto size() const { return localizations.size(); }

  private:
	void readFromFile(const std::filesystem::path& fileName, bool replace);
	void readFromStream(std::istream& theStream, bool replace);

	[[nodiscard]] static std::optional<std::string> determineLanguageForFile(const std::string& text);
	[[nodiscard]] static std::pair<std::string, std::string> determineKeyLocalisationPair(const std::string& text);
	[[nodiscard]] static std::string removeUTF8BOM(const std::string& text);
	[[nodiscard]] static bool isReplaceFile(const std::filesystem::path& fileName);
	[[nodiscard]] static bool isUselessFile(const std::filesystem::path& fileName);

	std::map<std::string, std::map<std::string, std::string>> localizations; // key, map<language, value>
};
} // namespace EU5

#endif // EU5_LOCALIZATION_LOADER_H
