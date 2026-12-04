#include "Continent.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <ranges>

EU5::Continent::Continent(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

bool EU5::Continent::continentContainsLocation(const std::string& location) const
{
	for (const auto& superRegion: superRegions | std::views::values)
		if (superRegion->superRegionContainsLocation(location))
			return true;
	return false;
}

void EU5::Continent::registerKeys()
{
	registerKeyword("not_eligible_for_dynamic_country_name", commonItems::ignoreItem); // A naming flag sprinkled across every level, not a child.
	registerRegex(R"([\w_]+)", [this](const std::string& superRegionName, std::istream& theStream) {
		superRegions.emplace(superRegionName, std::make_shared<SuperRegion>(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}