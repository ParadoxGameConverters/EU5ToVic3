#include "GeographicRegion.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

V3::GeographicRegion::GeographicRegion(std::istream& theStream, std::string theName): name(std::move(theName))
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::GeographicRegion::registerKeys()
{
	registerKeyword("short_key", [this](std::istream& theStream) {
		shortKey = commonItems::getString(theStream);
	});
	registerKeyword("strategic_regions", [this](std::istream& theStream) {
		for (const auto& strategicRegion: commonItems::getStrings(theStream))
		{
			// Vanilla always writes sr:region_x, but a bare region_x means the same thing, so we take both.
			if (strategicRegion.starts_with("sr:"))
				strategicRegions.emplace(strategicRegion.substr(3));
			else
				strategicRegions.emplace(strategicRegion);
		}
	});
	registerKeyword("state_regions", [this](std::istream& theStream) {
		for (const auto& stateName: commonItems::getStrings(theStream))
			stateRegions.emplace(stateName);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
