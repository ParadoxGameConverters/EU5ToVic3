#include "Area.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <ranges>

EU5::Area::Area(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Area::registerKeys()
{
	registerKeyword("not_eligible_for_dynamic_country_name", commonItems::ignoreItem); // A naming flag sprinkled across every level, not a child.
	registerRegex(R"([\w_]+)", [this](const std::string& provinceName, std::istream& theStream) {
		provinces.emplace(provinceName, std::make_shared<Province>(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool EU5::Area::areaContainsLocation(const std::string& theLocation) const
{
	for (const auto& province: provinces | std::views::values)
		if (province->provinceContainsLocation(theLocation))
			return true;
	return false;
}
