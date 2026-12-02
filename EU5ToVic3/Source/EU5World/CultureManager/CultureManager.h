#ifndef EU5_CULTURE_MANAGER_H
#define EU5_CULTURE_MANAGER_H
#include "Parser.h"
#include "SaveCulture.h"
#include <map>

/* Runtime culture database from the save. Maps save IDs to culture names, and knows which of those the installation never heard of. */

namespace EU5
{
class CultureLoader;
class CultureManager: commonItems::parser
{
  public:
	CultureManager() = default;

	void loadCultures(std::istream& theStream);
	void flagDynamicCultures(const CultureLoader& cultureLoader) const;

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] std::shared_ptr<SaveCulture> getCulture(int theID) const;
	[[nodiscard]] std::optional<std::string> getCultureName(int theID) const;
	[[nodiscard]] std::vector<std::shared_ptr<SaveCulture>> getDynamicCultures() const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<int, std::shared_ptr<SaveCulture>> cultures;
};
} // namespace EU5

#endif // EU5_CULTURE_MANAGER_H
