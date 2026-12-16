#ifndef EU5_LANGUAGE_PARSER_H
#define EU5_LANGUAGE_PARSER_H
#include "Color.h"
#include "Parser.h"
#include <map>
#include <memory>

/* EU5 cultures don't carry name lists, languages do. A language can also have dialects, which are full languages of their own
 * (with their own name lists, or none at all). Cultures and location save data can point to either a language or a dialect.
 */

namespace EU5
{
class LanguageParser: commonItems::parser
{
  public:
	LanguageParser() = default;
	LanguageParser(std::istream& theStream,
		 const commonItems::Color::Factory& colorFactory,
		 const std::string& description); // "Language french_language", for warnings

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getFamily() const { return family; }
	[[nodiscard]] const auto& getMaleNames() const { return maleNames; }
	[[nodiscard]] const auto& getFemaleNames() const { return femaleNames; }
	[[nodiscard]] const auto& getDynastyNames() const { return dynastyNames; }
	[[nodiscard]] const auto& getLowbornNames() const { return lowbornNames; }
	[[nodiscard]] const auto& getDialects() const { return dialects; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory, const std::string& description);

	parser dialectsParser;

	std::optional<commonItems::Color> color;
	std::string family;
	std::vector<std::string> maleNames; // These are mostly loc keys (name_john), with the odd raw name thrown in.
	std::vector<std::string> femaleNames;
	std::vector<std::string> dynastyNames;
	std::vector<std::string> lowbornNames; // Commoner surnames, mostly raw (Brenner, Kant), with the odd loc key.
	std::map<std::string, std::shared_ptr<LanguageParser>> dialects;
};
} // namespace EU5

#endif // EU5_LANGUAGE_PARSER_H
