#ifndef EU5_RELIGION_H
#define EU5_RELIGION_H
#include "Color.h"
#include <optional>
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
};

struct ReligionGroup
{
	std::string name;
	std::optional<commonItems::Color> color;
};
} // namespace EU5

#endif // EU5_RELIGION_H
