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
		// Look before we leap, a "geographic_region_x = none" would otherwise swallow whatever comes after it.
		const auto regionBlob = commonItems::stringOfItem(theStream).getString();
		if (regionBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Geographic region " << regionName << " is not a block (" << regionBlob << "). Ignoring.";
			return;
		}
		std::stringstream regionStream(regionBlob);
		const auto region = std::make_shared<GeographicRegion>(regionStream, regionName);

		if (region->getStrategicRegions().empty() && region->getStateRegions().empty())
			Log(LogLevel::Warning) << "Geographic region " << regionName << " lists neither strategic regions nor states. It will match nothing.";
		if (geographicRegions.contains(regionName))
			Log(LogLevel::Warning) << "Geographic region " << regionName << " is defined twice. The later definition wins.";

		geographicRegions[regionName] = region;
	});
}
