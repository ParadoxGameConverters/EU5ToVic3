#ifndef OUT_WORLD_H
#define OUT_WORLD_H
#include "Configuration.h"
#include "ConverterVersion.h"
#include "V3World/V3World.h"
#include <ostream>

namespace OUT
{

void exportWorld(const Configuration& configuration, const V3::World& world, const commonItems::ConverterVersion& converterVersion);
void exportVersion(const std::filesystem::path& outputName, const commonItems::ConverterVersion& converterVersion);
void outBookmark(std::ostream& output, Configuration::STARTDATE startDate, const DatingData& datingData);
void exportBookmark(const std::filesystem::path& outputName, const Configuration& configuration, const DatingData& datingData);
void copyCustomFlags(const std::filesystem::path& outputName);

} // namespace OUT

#endif // OUT_WORLD_H
