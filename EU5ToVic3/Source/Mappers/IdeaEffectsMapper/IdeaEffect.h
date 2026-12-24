#ifndef IDEA_EFFECT_H
#define IDEA_EFFECT_H
#include <optional>
#include <set>
#include <string>

namespace mappers
{
struct IdeaEffect
{
	[[nodiscard]] auto getTechMod() const { return adm + dip + mil; }

	int literacy = 0;
	int adm = 0;
	int dip = 0;
	int mil = 0;
	std::set<std::string> rulingInterestGroups;
	std::optional<std::string> strongestInterestGroup; // the ruling one with the most points, the ruler's own
};
} // namespace mappers

#endif // IDEA_EFFECT_H
