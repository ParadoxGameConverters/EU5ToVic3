#ifndef CULTURE_DEFINITION_LOADER_H
#define CULTURE_DEFINITION_LOADER_H
#include "CultureDef.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

/* Vic3 culture definitions, from vanilla and blankMod (Decentralized World's among them) alike. Mods (and blankMod) are free to use the
 * INJECT:/REPLACE:/TRY_INJECT:/TRY_REPLACE:/INJECT_OR_CREATE:/REPLACE_OR_CREATE: prefixes on top of vanilla definitions,
 * and we apply those the way the game would, so what we hold is what the game will see.
 */

namespace mappers
{
enum class CultureDefinitionOperation
{
	Assign,
	Inject,
	Replace,
	TryInject,
	TryReplace,
	InjectOrCreate,
	ReplaceOrCreate
};

class CultureDefinitionLoader: commonItems::parser
{
  public:
	CultureDefinitionLoader() = default;
	void loadDefinitions(const commonItems::ModFilesystem& modFS);
	void loadDefinitions(std::istream& theStream);

	[[nodiscard]] const auto& getDefinitions() const { return cultureDefinitions; }

  private:
	void registerKeys();
	void applyDefinition(CultureDefinitionOperation operation, const CultureDef& cultureDefinition);
	void injectDefinition(CultureDefinitionOperation operation, const CultureDef& cultureDefinition);
	void replaceDefinition(CultureDefinitionOperation operation, const CultureDef& cultureDefinition);
	static void injectCultureDefinition(CultureDef& target, const CultureDef& source);

	std::map<std::string, CultureDef> cultureDefinitions;
};
} // namespace mappers

#endif // CULTURE_DEFINITION_LOADER_H
