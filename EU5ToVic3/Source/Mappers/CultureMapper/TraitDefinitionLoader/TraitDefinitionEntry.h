#ifndef TRAIT_DEFINITION_ENTRY_H
#define TRAIT_DEFINITION_ENTRY_H
#include "Parser.h"
#include "TraitDef.h"

namespace mappers
{
class TraitDefinitionEntry: commonItems::parser
{
  public:
	explicit TraitDefinitionEntry(std::istream& theStream);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getTraitDef() const { return traitDef; }

  private:
	void registerKeys();

	TraitDef traitDef;
};
} // namespace mappers

#endif // TRAIT_DEFINITION_ENTRY_H
