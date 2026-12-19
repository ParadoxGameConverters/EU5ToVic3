#ifndef NAME_LIST_MAPPER_H
#define NAME_LIST_MAPPER_H
#include "NameListMapping.h"
#include "Parser.h"
#include <filesystem>

/* EU5 keeps names on languages, so a generated culture normally borrows the names of the language (or dialect) it speaks.
 * This mapper is the exception list: cultures, dialects, languages or groups whose EU5 names we don't have or don't like,
 * and which get a name pool from name_lists.txt instead. Same order of specificity as the trait maps.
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

	using Listing = const std::set<std::string>& (NameListMapping::*)() const;
	[[nodiscard]] std::optional<NameListMapping> findListing(const std::string& key, const Listing& listing) const;

	std::vector<NameListMapping> mappings;
};
} // namespace mappers

#endif // NAME_LIST_MAPPER_H
