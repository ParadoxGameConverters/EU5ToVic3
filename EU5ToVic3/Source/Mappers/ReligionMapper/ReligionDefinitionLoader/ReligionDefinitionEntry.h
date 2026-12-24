#ifndef RELIGION_DEFINITION_ENTRY_H
#define RELIGION_DEFINITION_ENTRY_H
#include "Parser.h"
#include "ReligionDef.h"

namespace mappers
{
class ReligionDefinitionEntry: commonItems::parser
{
  public:
	ReligionDefinitionEntry(std::istream& theStream, const std::string& description); // "Religion catholic", for warnings

	using commonItems::parser::foundScalar; // Did a mod give a lone value (religion = none) where the block should be?
	using commonItems::parser::getScalar;

	[[nodiscard]] const auto& getReligionDef() const { return religionDef; }

  private:
	void registerKeys(const std::string& description);

	ReligionDef religionDef;
};
} // namespace mappers

#endif // RELIGION_DEFINITION_ENTRY_H
