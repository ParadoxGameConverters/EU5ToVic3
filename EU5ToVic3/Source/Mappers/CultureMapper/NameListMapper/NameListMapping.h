#ifndef NAME_LIST_MAPPING_H
#define NAME_LIST_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class NameListMapping: commonItems::parser
{
  public:
	explicit NameListMapping(std::istream& theStream);

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] const auto& getCultureGroups() const { return cultureGroups; }
	[[nodiscard]] const auto& getLanguages() const { return languages; }
	[[nodiscard]] const auto& getDialects() const { return dialects; }
	[[nodiscard]] const auto& getNamePools() const { return namePools; }

  private:
	void registerkeys();

	std::set<std::string> cultures;
	std::set<std::string> cultureGroups;
	std::set<std::string> languages;
	std::set<std::string> dialects;
	std::vector<std::string> namePools; // More than one means we merge them.
};
} // namespace mappers

#endif // NAME_LIST_MAPPING_H
