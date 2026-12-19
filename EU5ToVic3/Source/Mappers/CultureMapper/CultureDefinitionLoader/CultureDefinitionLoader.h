#ifndef CULTURE_DEFINITION_LOADER_H
#define CULTURE_DEFINITION_LOADER_H
#include "CultureDef.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

/* Vic3 culture definitions, from vanilla, Decentralized World and blankMod alike. Mods (and blankMod) are free to use the
 * INJECT:/REPLACE:/TRY_INJECT:/TRY_REPLACE:/INJECT_OR_CREATE:/REPLACE_OR_CREATE: prefixes on top of vanilla definitions,
 * and we apply those the way the game would, so what we hold is what the game will see.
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
	static void injectCultureDefinition(CultureDef& target, const CultureDef& source);
	static void materializeCultureDefinition(CultureDef& cultureDefinition);
	void applyDefinition(CultureDef cultureDefinition);
	void injectDefinition(CultureDef cultureDefinition);
	void replaceDefinition(CultureDef cultureDefinition);
	void registerKeys();

	std::map<std::string, CultureDef> cultureDefinitions;
	bool skipProcessing = true; // skip processing for cultures not loaded from 99_<...>.txt!
	bool skipExport = true;		 // skip export for cultures loaded from */blankMod/*
};
} // namespace mappers

#endif // CULTURE_DEFINITION_LOADER_H
