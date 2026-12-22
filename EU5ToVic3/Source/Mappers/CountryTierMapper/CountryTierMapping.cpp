#include "CountryTierMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CountryTierMapping::CountryTierMapping(std::istream& theStream, std::string theName): name(std::move(theName))
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryTierMapping::registerKeys()
{
	registerKeyword("size", [this](std::istream& theStream) {
		size = commonItems::getInt(theStream);
	});
	registerKeyword("size_provinces", [this](std::istream& theStream) {
		sizeProvinces = commonItems::getInt(theStream);
	});
	registerKeyword("rank", [this](std::istream& theStream) {
		rank = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CountryTierMapping::matchTier(const std::string& incRank, const int incSize, const std::optional<int> incProvinces) const
{
	// A link without a rank goes for any rank, but a link without any condition at all matches nothing.
	if (!rank && !size && !sizeProvinces)
		return std::nullopt;
	if (rank && incRank != *rank)
		return std::nullopt;
	if (size && incSize > *size)
		return std::nullopt;
	// Countries without land of their own yet (secession nations) have no provinces to count.
	if (sizeProvinces && (!incProvinces || *incProvinces > *sizeProvinces))
		return std::nullopt;
	return name;
}
