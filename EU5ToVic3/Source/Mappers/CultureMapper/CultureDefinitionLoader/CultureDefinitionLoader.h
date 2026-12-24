#ifndef CULTURE_DEFINITION_LOADER_H
#define CULTURE_DEFINITION_LOADER_H
#include "CultureDef.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

/* Vic3 culture definitions, from vanilla and blankMod (Decentralized World's among them) alike. Mods (and blankMod) are free to
 * change vanilla definitions with prefixes (Helpers/DefinitionOperation.h), and we apply those the way the game would, so what we
 * hold is what the game will see.
 */

namespace mappers
{
class CultureDefinitionLoader: commonItems::parser
{
  public:
	CultureDefinitionLoader() = default;
	void loadDefinitions(const commonItems::ModFilesystem& modFS);
	void loadDefinitions(std::istream& theStream);

	[[nodiscard]] const auto& getDefinitions() const { return cultureDefinitions; }

  private:
	void registerKeys();
	static void injectCultureDefinition(CultureDef& target, const CultureDef& source);

	std::map<std::string, CultureDef> cultureDefinitions;
};
} // namespace mappers

#endif // CULTURE_DEFINITION_LOADER_H
