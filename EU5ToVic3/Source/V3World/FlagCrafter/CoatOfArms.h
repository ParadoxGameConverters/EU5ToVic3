#ifndef V3_COAT_OF_ARMS_H
#define V3_COAT_OF_ARMS_H
#include <map>
#include <optional>
#include <string>
#include <vector>

/* A Vic3 coat of arms as we'll write it into common/coat_of_arms/coat_of_arms. Everything in here is already translated and checked
 * against Vic3: textures are Vic3's own or ones we bring along from EU5, colors are Vic3 named colors, colorN references or rgb literals,
 * parents are coats we write ourselves. Values are ready for direct dump. These values are open to ease management.
 */

namespace V3
{
struct EmblemInstance
{
	std::vector<double> position;
	std::vector<double> scale;
	std::vector<double> offset;
	std::optional<double> rotation;
	std::optional<double> depth;
};

struct Emblem
{
	std::string texture;
	std::map<std::string, std::string> colors; // color1 -> "red", color2 -> color1, color3 -> rgb { 1 2 3 }
	std::vector<int> mask;
	std::vector<EmblemInstance> instances;
};

struct CoatOfArms
{
	std::string pattern;
	std::map<std::string, std::string> colors;
	std::vector<Emblem> texturedEmblems;
	std::vector<Emblem> coloredEmblems;
	std::vector<CoatOfArms> subs;
	std::vector<EmblemInstance> instances; // for subs
	std::string parent;
};
} // namespace V3

#endif // V3_COAT_OF_ARMS_H
