#ifndef DLC_FEATURE_SCANNER_H
#define DLC_FEATURE_SCANNER_H
#include "Parser.h"
#include <set>

/* Every has_dlc_feature in a block, however deep. */

namespace V3
{
class DLCFeatureScanner: commonItems::parser
{
  public:
	DLCFeatureScanner() = default;
	explicit DLCFeatureScanner(std::istream& theStream);

	[[nodiscard]] const auto& getFeatures() const { return features; }

  private:
	void registerKeys();

	std::set<std::string> features;
};
} // namespace V3

#endif // DLC_FEATURE_SCANNER_H
