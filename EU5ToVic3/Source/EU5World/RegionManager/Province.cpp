#include "Province.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Province::Province(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

EU5::Province::Province(const std::vector<std::string>& theLocations)
{
	for (const auto& location: theLocations)
		locations.emplace(location);
}

void EU5::Province::registerKeys()
{
	// Locations are a plain list, but the odd province hides a naming flag among them.
	registerKeyword("not_eligible_for_dynamic_country_name", commonItems::ignoreItem);
	registerRegex(commonItems::stringRegex, [this](const std::string& location, std::istream& unused) {
		locations.emplace(location);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool EU5::Province::provinceContainsLocation(const std::string& location) const
{
	return locations.contains(location);
}
