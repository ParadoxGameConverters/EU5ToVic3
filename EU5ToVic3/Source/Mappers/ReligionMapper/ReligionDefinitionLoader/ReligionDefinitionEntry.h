#ifndef RELIGION_DEFINITION_ENTRY_H
#define RELIGION_DEFINITION_ENTRY_H
#include "Parser.h"
#include "ReligionDef.h"

namespace mappers
{
class ReligionDefinitionEntry: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;
	explicit ReligionDefinitionEntry(std::istream& theStream);

	[[nodiscard]] const auto& getReligionDef() const { return religionDef; }

  private:
	void registerkeys();

	ReligionDef religionDef;
};
} // namespace mappers

#endif // RELIGION_DEFINITION_ENTRY_H
