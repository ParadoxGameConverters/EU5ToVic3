#ifndef ADVANCE_CATEGORY_MAPPER_H
#define ADVANCE_CATEGORY_MAPPER_H
#include "Parser.h"
#include <map>
#include <optional>
#include <set>

/* advance_categories.txt sorts the keys of EU5 advances by what they count towards:
 *		military = { unlock_unit discipline ... }	-> mil
 *		production = { unlock_building global_merchant_power ... } -> dip, which TechValues counts towards production techs
 *		society = { unlock_law monthly_legitimacy ... } -> adm
 *		ignore = { age requires icon ... }			-> the advance's setup, not its effects
 * A key listed nowhere is unknown: it doesn't vote, and the loader reports it.
 */

namespace mappers
{
class AdvanceCategoryMapper: commonItems::parser
{
  public:
	AdvanceCategoryMapper() = default;

	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getCategory(const std::string& key) const; // mil, dip or adm; nothing for ignored and unknown keys.
	[[nodiscard]] bool isKnown(const std::string& key) const { return categories.contains(key) || ignoredKeys.contains(key); }

  private:
	void registerKeys();
	void loadCategory(std::istream& theStream, const std::string& category);

	std::map<std::string, std::string> categories; // key -> mil, dip or adm
	std::set<std::string> ignoredKeys;
};
} // namespace mappers

#endif // ADVANCE_CATEGORY_MAPPER_H
