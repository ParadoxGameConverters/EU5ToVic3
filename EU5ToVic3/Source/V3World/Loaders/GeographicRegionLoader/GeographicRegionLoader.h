#ifndef V3_GEOGRAPHIC_REGION_LOADER_H
#define V3_GEOGRAPHIC_REGION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"

namespace V3
{
class GeographicRegion;
class GeographicRegionLoader: commonItems::parser
{
  public:
	GeographicRegionLoader() = default;

	void loadGeographicRegions(const commonItems::ModFilesystem& modFS);
	void loadGeographicRegions(std::istream& theStream);

	[[nodiscard]] const auto& getGeographicRegions() const { return geographicRegions; }

  private:
	void registerKeys();

	std::map<std::string, std::shared_ptr<GeographicRegion>> geographicRegions;
};
} // namespace V3
#endif // V3_GEOGRAPHIC_REGION_LOADER_H
