#ifndef DEFINITION_OPERATION_H
#define DEFINITION_OPERATION_H
#include "Log.h"
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <utility>

/* Vic3 mods can prefix a definition to change one that already exists: REPLACE:heritage_slavic = { ... }.
 * REPLACE takes the place of the old definition, INJECT adds to it. If there is no old definition, REPLACE and INJECT are errors,
 * TRY_REPLACE and TRY_INJECT do nothing, and REPLACE_OR_CREATE and INJECT_OR_CREATE make a new one.
 */

namespace helpers
{
enum class DefinitionOperation
{
	Assign, // no prefix
	Inject,
	Replace,
	TryInject,
	TryReplace,
	InjectOrCreate,
	ReplaceOrCreate
};

// REPLACE:heritage_slavic is a Replace of heritage_slavic.
[[nodiscard]] inline std::pair<DefinitionOperation, std::string> splitDefinitionKey(const std::string& key)
{
	using enum DefinitionOperation;
	constexpr std::array<std::pair<std::string_view, DefinitionOperation>, 6> prefixes{{
		 {"INJECT:", Inject},
		 {"REPLACE:", Replace},
		 {"TRY_INJECT:", TryInject},
		 {"TRY_REPLACE:", TryReplace},
		 {"INJECT_OR_CREATE:", InjectOrCreate},
		 {"REPLACE_OR_CREATE:", ReplaceOrCreate},
	}};
	for (const auto& [prefix, operation]: prefixes)
		if (key.starts_with(prefix))
			return {operation, key.substr(prefix.size())};
	return {Assign, key};
}

// Files the definition under its name, the way the operation says. inject(target, source) adds the source to an existing target.
// The description says what we're defining ("culture definition"), for the warnings.
template <typename Definition, typename Injector>
void applyDefinition(std::map<std::string, Definition>& definitions,
	 const DefinitionOperation operation,
	 const Definition& definition,
	 Injector inject,
	 const std::string_view description)
{
	using enum DefinitionOperation;
	const auto existing = definitions.find(definition.name);
	const auto exists = existing != definitions.end();
	switch (operation)
	{
		case Assign:
		case ReplaceOrCreate:
			definitions.insert_or_assign(definition.name, definition);
			return;
		case Replace:
		case TryReplace:
			if (exists)
				existing->second = definition;
			else if (operation == Replace)
				Log(LogLevel::Warning) << "REPLACE requested for missing " << description << " " << definition.name << ".";
			return;
		case Inject:
		case TryInject:
		case InjectOrCreate:
			if (exists)
				inject(existing->second, definition);
			else if (operation == InjectOrCreate)
				definitions.emplace(definition.name, definition);
			else if (operation == Inject)
				Log(LogLevel::Warning) << "INJECT requested for missing " << description << " " << definition.name << ".";
			return;
	}
}
} // namespace helpers

#endif // DEFINITION_OPERATION_H
