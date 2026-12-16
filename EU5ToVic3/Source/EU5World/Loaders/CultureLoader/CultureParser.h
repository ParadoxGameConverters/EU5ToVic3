#ifndef EU5_CULTURE_PARSER_H
#define EU5_CULTURE_PARSER_H
#include "Color.h"
#include "Parser.h"
#include <vector>

namespace EU5
{
class CultureParser: commonItems::parser
{
  public:
	CultureParser() = default;
	CultureParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory, const std::string& description); // "Culture french", for warnings

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getLanguage() const { return language; } // This can be a language or a dialect.
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getCultureGroups() const { return cultureGroups; }

	void setColor(const commonItems::Color& theColor) { color = theColor; }
	void setCultureGroups(const std::vector<std::string>& theGroups) { cultureGroups = theGroups; }
	void setLanguage(const std::string& theLanguage) { language = theLanguage; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory, const std::string& description);

	std::string language;
	std::optional<commonItems::Color> color;
	std::vector<std::string> cultureGroups; // Order matters, the more unique groups come first by convention.
};
} // namespace EU5

#endif // EU5_CULTURE_PARSER_H
