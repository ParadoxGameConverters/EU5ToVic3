#ifndef RELIGION_DEF_H
#define RELIGION_DEF_H
#include "Color.h"
#include <map>
#include <optional>
#include <set>
#include <string>

namespace mappers
{
struct ReligionDef
{
	std::string name;
	std::string texture;
	std::string heritage;
	std::optional<commonItems::Color> color;
	std::set<std::string> taboos;
	bool skipExport = false; // loaded from vanilla or blankMod, so the game has it already.

	std::map<std::string, std::string> locBlock;
};
} // namespace mappers

#endif // RELIGION_DEF_H
