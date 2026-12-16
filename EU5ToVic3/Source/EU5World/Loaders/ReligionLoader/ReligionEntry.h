#ifndef EU5_RELIGION_ENTRY_H
#define EU5_RELIGION_ENTRY_H
#include "Color.h"
#include "Parser.h"

namespace EU5
{
class ReligionEntry: commonItems::parser
{
  public:
	ReligionEntry(std::istream& theStream, const commonItems::Color::Factory& colorFactory, const std::string& description); // "Religion catholic", for warnings

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getGroup() const { return group; }
	[[nodiscard]] const auto& getColor() const { return color; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory, const std::string& description);

	std::string group;
	std::optional<commonItems::Color> color;
};
} // namespace EU5

#endif // EU5_RELIGION_ENTRY_H
