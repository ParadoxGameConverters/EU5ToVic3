#ifndef CULTURE_TRAIT_MAPPER_H
#define CULTURE_TRAIT_MAPPER_H
#include "CultureTraitMapping.h"
#include "Parser.h"
#include <filesystem>

/* When we make a Vic3 culture out of an EU5 one, it needs Vic3 traits: a heritage, a language and possibly some traditions. They come
 * from three files, culture_trait_heritage_map.txt (which also has the looks and obsessions), culture_trait_language_map.txt and
 *culture_trait_tradition_map.txt.
 *
 * Each file is searched separately, by whatever we know about the EU5 culture. Take mizrahi, who speak levantine_dialect, a dialect of
 * arabic_language, and belong to arabic_group and jewish_group. We look for:
 *		1. eu5 = mizrahi
 *		2. eu5dialect = levantine_dialect
 *		3. eu5language = arabic_language
 *		4. eu5group = arabic_group, then eu5group = jewish_group
 * and stop at the first one we find.
 *
 * A culture without a heritage gets no traits at all. One without a language or traditions gets the rest.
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
	void registerHeritageKeys();
	void registerLanguageKeys();
	void registerTraditionKeys();
	[[nodiscard]] static std::optional<CultureTraitMapping> findMapping(const std::vector<CultureTraitMapping>& mappings,
		 const std::string& eu5Culture,
		 const std::vector<std::string>& eu5CultureGroups,
		 const std::string& eu5Language,
		 const std::string& eu5Dialect);

	std::vector<CultureTraitMapping> heritageMappings;
	std::vector<CultureTraitMapping> languageMappings;
	std::vector<CultureTraitMapping> traditionMappings;
};
} // namespace mappers

#endif // CULTURE_TRAIT_MAPPER_H
