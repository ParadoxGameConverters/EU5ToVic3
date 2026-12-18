#ifndef CASUS_BELLI_MAPPING_H
#define CASUS_BELLI_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class CasusBelliMapping: commonItems::parser
{
  public:
	explicit CasusBelliMapping(std::istream& theStream);

	[[nodiscard]] const auto& getDiplomaticPlay() const { return diplomaticPlay; }
	[[nodiscard]] const auto& getCasusBelli() const { return casusBelli; }

  private:
	void registerKeys();

	std::string diplomaticPlay;
	std::set<std::string> casusBelli;
};
} // namespace mappers

#endif // CASUS_BELLI_MAPPING_H
