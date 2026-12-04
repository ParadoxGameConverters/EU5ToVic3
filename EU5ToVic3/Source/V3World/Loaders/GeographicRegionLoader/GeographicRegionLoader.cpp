#include "GeographicRegionLoader.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "GeographicRegion.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <sstream>

void V3::GeographicRegionLoader::loadGeographicRegions(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/geographic_regions"))
	{
		if (fileName.extension() != ".txt")
			continue;
		parseFile(fileName);
	}
	clearRegisteredKeywords();
}

void V3::GeographicRegionLoader::loadGeographicRegions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::GeographicRegionLoader::registerKeys()
{
	registerKeyword(commonItems::utf8BOM, commonItems::ignoreItem);
	registerRegex(commonItems::catchallRegex, [this](const std::string& regionName, std::istream& theStream) {
		// A "geographic_region_x = none" comes to us as a lone value.
		const auto region = std::make_shared<GeographicRegion>(theStream, regionName);
		if (region->foundScalar())
		{
			Log(LogLevel::Warning) << "Geographic region " << regionName << " is not a block (" << *region->getScalar() << "). Ignoring.";
			return;
		}

		if (region->getStrategicRegions().empty() && region->getStateRegions().empty())
			Log(LogLevel::Warning) << "Geographic region " << regionName << " lists neither strategic regions nor states. It will match nothing.";
		if (geographicRegions.contains(regionName))
			Log(LogLevel::Warning) << "Geographic region " << regionName << " is defined twice. The later definition wins.";

		geographicRegions[regionName] = region;
	});
}
