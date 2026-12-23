#ifndef NAME_LIST_MAPPER_H
#define NAME_LIST_MAPPER_H
#include "NameListMapping.h"
#include "Parser.h"
#include <filesystem>

/* When we make a Vic3 culture out of an EU5 one, its people get the names of the EU5 language (or dialect) they speak.
 * name_list_map.txt is for the exceptions: it links cultures, dialects, languages or culture groups to lists in name_lists.txt, and
 * those names replace the EU5 ones. We look for a link in the same order as CultureTraitMapper.
 */

namespace mappers
{
class NameListMapper: commonItems::parser
{
  public:
	NameListMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<NameListMapping> getNamesForCulture(const std::string& eu5Culture,
		 const std::vector<std::string>& eu5CultureGroups,
		 const std::string& eu5Language = {},
		 const std::string& eu5Dialect = {}) const;

  private:
	void registerKeys();

	std::vector<NameListMapping> mappings;
};
} // namespace mappers

#endif // NAME_LIST_MAPPER_H
