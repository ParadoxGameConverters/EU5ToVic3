#ifndef EU5_CULTURE_MANAGER_H
#define EU5_CULTURE_MANAGER_H
#include "Parser.h"
#include "SaveCulture.h"
#include <map>

/* Runtime culture database from the save. Maps save IDs to culture names, and knows which of those come from mods that are missing. */

namespace EU5
{
class CultureLoader;
class CultureManager: commonItems::parser
{
  public:
	CultureManager() = default;

	void loadCultures(std::istream& theStream);
	void flagCulturesFromMissingMods(const CultureLoader& cultureLoader) const;

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] std::shared_ptr<SaveCulture> getCulture(int theID) const;
	[[nodiscard]] std::optional<std::string> getCultureName(int theID) const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<int, std::shared_ptr<SaveCulture>> cultures;
};
} // namespace EU5

#endif // EU5_CULTURE_MANAGER_H
