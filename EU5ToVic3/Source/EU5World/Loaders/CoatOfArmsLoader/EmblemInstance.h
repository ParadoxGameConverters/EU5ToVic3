#ifndef EU5_EMBLEM_INSTANCE_H
#define EU5_EMBLEM_INSTANCE_H
#include "Parser.h"

/* Where and how an emblem or a sub-coat is drawn. We render nothing, so we keep only what's actually written down and let Vic3 fill in its
 * own defaults for the rest. */

namespace EU5
{
class EmblemInstance: commonItems::parser
{
  public:
	EmblemInstance() = default;
	explicit EmblemInstance(std::istream& theStream);

	[[nodiscard]] const auto& getPosition() const { return position; }
	[[nodiscard]] const auto& getScale() const { return scale; }
	[[nodiscard]] const auto& getOffset() const { return offset; }
	[[nodiscard]] const auto& getRotation() const { return rotation; }
	[[nodiscard]] const auto& getDepth() const { return depth; }

  private:
	void registerKeys();

	std::vector<double> position;	  // Default is the center. Targets CENTER of emblem.
	std::vector<double> scale;		  // Relative to image size. Negative flips. Defaults to "across entire image".
	std::vector<double> offset;	  // Used in sub-coat instances. UPPER LEFT corner targets UPPER LEFT corner of subcoat.
	std::optional<double> rotation; // Degrees, clockwise.
	std::optional<double> depth;	  // Drawing order: higher is further back, default 0 in front, equal depths keep file order.
};
} // namespace EU5

#endif // EU5_EMBLEM_INSTANCE_H
