#ifndef CULTURE_DEFINITION_ENTRY_H
#define CULTURE_DEFINITION_ENTRY_H
#include "CultureDef.h"
#include "Parser.h"

namespace mappers
{
class CultureDefinitionEntry: commonItems::parser
{
  public:
	explicit CultureDefinitionEntry(std::istream& theStream);

	using commonItems::parser::foundScalar; // Did a mod give a lone value (culture = none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getCultureDef() const { return cultureDef; }

  private:
	void registerkeys();
	static void loadNames(std::istream& theStream, std::set<std::string>& target);

	parser ethStripper;

	CultureDef cultureDef;
};
} // namespace mappers

#endif // CULTURE_DEFINITION_ENTRY_H
