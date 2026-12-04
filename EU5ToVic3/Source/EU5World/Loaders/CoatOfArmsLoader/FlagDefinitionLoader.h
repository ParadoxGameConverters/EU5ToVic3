#ifndef EU5_FLAG_DEFINITION_LOADER_H
#define EU5_FLAG_DEFINITION_LOADER_H
#include "FlagDefinition.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>

/* EU5 flag definition lists, the .txt files in main_menu/common/flag_definitions. Same system as Vic3's:
 *
 *		SWE = {
 *			includes = SOME_OTHER_LIST
 *			flag_definition = { coa = SWE priority = 1 }
 *			flag_definition = { coa = SWE_cross priority = 50 trigger = { coa_def_reformation_age_4_trigger = yes } }
 *		}
 *
 * A country's save entry says flag=SWE. If there's a list by that name, the valid definition with the highest priority tells the coat of
 * arms; the DEFAULT list is always included. If there's no list or nothing in it is valid, the game uses the flag key as the coat's key.
 */

namespace EU5
{
class FlagDefinitionLoader: commonItems::parser
{
  public:
	FlagDefinitionLoader() = default;

	void loadFlagDefinitions(const commonItems::ModFilesystem& modFS);
	void loadFlagDefinitions(std::istream& theStream);

	[[nodiscard]] const auto& getFlagDefinitionLists() const { return flagDefinitionLists; }
	[[nodiscard]] std::optional<std::string> getCoAKey(const std::string& listName, const CoAContext& context) const;

  private:
	void registerKeys();
	void collectDefinitions(const std::string& listName, std::set<std::string>& seenLists, std::vector<FlagDefinition>& definitions) const;

	parser listParser;
	std::vector<FlagDefinition> currentDefinitions;
	std::vector<std::string> currentIncludes;

	std::map<std::string, std::vector<FlagDefinition>> flagDefinitionLists;
	std::map<std::string, std::vector<std::string>> includedLists;
};
} // namespace EU5

#endif // EU5_FLAG_DEFINITION_LOADER_H
