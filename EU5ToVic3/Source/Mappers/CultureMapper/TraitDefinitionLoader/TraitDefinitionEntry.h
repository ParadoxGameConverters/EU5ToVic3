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

	using commonItems::parser::foundScalar; // Did a mod give a lone value (trait = yes) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getTraitDef() const { return traitDef; }

  private:
	void registerKeys();

	TraitDef traitDef;
};
} // namespace mappers

#endif // TRAIT_DEFINITION_ENTRY_H
