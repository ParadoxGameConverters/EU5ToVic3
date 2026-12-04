#ifndef EU5_RELIGION_H
#define EU5_RELIGION_H
#include "Color.h"
#include <optional>
#include <set>
#include <string>

namespace EU5
{
struct Religion
{
	Religion() = default;
	explicit Religion(std::string theName, std::string theGroup = {}): name(std::move(theName)), group(std::move(theGroup)) {}
	bool operator==(const Religion& rhs) const { return name == rhs.name && group == rhs.group; }

	std::string name;
	std::string group;
	std::optional<commonItems::Color> color;
	std::set<std::string> tags; // gfx tags (christian_gfx, abrahamic_gfx...). These are our best hint at what a religion "is" for Vic3 traits.
	std::string language;		 // liturgical language, if any (church_slavonic_language)
};

struct ReligionGroup
{
	std::string name;
	std::optional<commonItems::Color> color;
};
} // namespace EU5

#endif // EU5_RELIGION_H
