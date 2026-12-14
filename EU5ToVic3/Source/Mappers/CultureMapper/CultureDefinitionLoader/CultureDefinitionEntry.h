#ifndef CULTURE_DEFINITION_ENTRY_H
#define CULTURE_DEFINITION_ENTRY_H
#include "CultureDef.h"
#include "Parser.h"

namespace mappers
{
class CultureDefinitionEntry: commonItems::parser
{
  public:
	explicit CultureDefinitionEntry(std::istream& theStream, bool skipProcessing, bool skipExport);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] const auto& getCultureDef() const { return cultureDef; }

  private:
	void registerkeys();
	void loadNames(std::istream& theStream, std::set<std::string>& target);

	parser ethStripper;

	CultureDef cultureDef;
};
} // namespace mappers

#endif // CULTURE_DEFINITION_ENTRY_H
