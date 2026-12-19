#ifndef CULTURE_TRAIT_MAPPER_H
#define CULTURE_TRAIT_MAPPER_H
#include "CultureTraitMapping.h"
#include "Parser.h"
#include <filesystem>

/* EU5 cultures are flat, sit in any number of culture groups (most unique first), and speak a language or a dialect of one.
 * We look for traits in that order of specificity: culture, dialect, language, then the groups one by one. First hit wins.
 * Heritage is mandatory for a match, language falls back to something (anything) so the game won't choke, traditions are optional.
 */

namespace mappers
{
class CultureTraitMapper: commonItems::parser
{
  public:
	CultureTraitMapper() = default;
	void loadMappingRules(const std::filesystem::path& heritageFilePath,
		 const std::filesystem::path& languageFilePath,
		 const std::filesystem::path& traditionFilePath);
	void loadMappingRules(std::istream& heritageStream, std::istream& languageStream, std::istream& traditionStream);

	[[nodiscard]] std::optional<CultureTraitMapping> getTraitsForCulture(const std::string& eu5Culture,
		 const std::vector<std::string>& eu5CultureGroups,
		 const std::string& eu5Language = {},
		 const std::string& eu5Dialect = {}) const;

  private:
	[[nodiscard]] static std::optional<CultureTraitMapping> findMapping(const std::vector<CultureTraitMapping>& mappings,
		 const std::string& eu5Culture,
		 const std::vector<std::string>& eu5CultureGroups,
		 const std::string& eu5Language,
		 const std::string& eu5Dialect);
	using Listing = const std::set<std::string>& (CultureTraitMapping::*)() const;
	[[nodiscard]] static std::optional<CultureTraitMapping> findListing(const std::vector<CultureTraitMapping>& mappings,
		 const std::string& key,
		 const Listing& listing);
	void registerHeritageKeys();
	void registerLanguageKeys();
	void registerTraditionKeys();

	std::vector<CultureTraitMapping> heritageMappings;
	std::vector<CultureTraitMapping> languageMappings;
	std::vector<CultureTraitMapping> traditionMappings;
};
} // namespace mappers

#endif // CULTURE_TRAIT_MAPPER_H
