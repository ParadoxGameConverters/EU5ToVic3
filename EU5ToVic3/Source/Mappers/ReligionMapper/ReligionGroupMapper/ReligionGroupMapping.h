#ifndef RELIGION_GROUP_MAPPING_H
#define RELIGION_GROUP_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class ReligionGroupMapping: commonItems::parser
{
  public:
	explicit ReligionGroupMapping(std::istream& theStream);

	[[nodiscard]] const auto& getHeritage() const { return heritage; }
	[[nodiscard]] const auto& getEU5Groups() const { return eu5groups; }
	[[nodiscard]] const auto& getTaboos() const { return taboos; }
	[[nodiscard]] const auto& getIcon() const { return icon; }

  private:
	void registerkeys();

	std::string heritage;
	std::set<std::string> eu5groups;
	std::set<std::string> taboos;
	std::string icon;
};
} // namespace mappers

#endif // RELIGION_GROUP_MAPPING_H
