#ifndef EU5_CULTURE_PARSER_H
#define EU5_CULTURE_PARSER_H
#include "Color.h"
#include "Parser.h"
#include <set>

namespace EU5
{
class CultureParser: commonItems::parser
{
  public:
	CultureParser() = default;
	CultureParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getLanguage() const { return language; } // This can be a language or a dialect.
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getTags() const { return tags; }
	[[nodiscard]] const auto& getCultureGroups() const { return cultureGroups; }

	void setColor(const commonItems::Color& theColor) { color = theColor; }
	void setCultureGroups(const std::vector<std::string>& theGroups) { cultureGroups = theGroups; }
	void setLanguage(const std::string& theLanguage) { language = theLanguage; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	std::string language;
	std::optional<commonItems::Color> color;
	std::set<std::string> tags;				 // gfx tags, european_gfx and such.
	std::vector<std::string> cultureGroups; // Order matters, the more unique groups come first by convention.
};
} // namespace EU5

#endif // EU5_CULTURE_PARSER_H
