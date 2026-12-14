#ifndef EU5_RELIGION_ENTRY_H
#define EU5_RELIGION_ENTRY_H
#include "Color.h"
#include "Parser.h"
#include <set>

namespace EU5
{
class ReligionEntry: commonItems::parser
{
  public:
	ReligionEntry(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getGroup() const { return group; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getTags() const { return tags; }
	[[nodiscard]] const auto& getLanguage() const { return language; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	std::string group;
	std::optional<commonItems::Color> color;
	std::set<std::string> tags;
	std::string language;
};
} // namespace EU5

#endif // EU5_RELIGION_ENTRY_H
