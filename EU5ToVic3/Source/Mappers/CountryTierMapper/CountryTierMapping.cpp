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
		const auto theSize = commonItems::getInt(theStream);
		if (theSize >= 0) // a negative size is a typo, and would otherwise wrap around into "any size".
			size = static_cast<size_t>(theSize);
	});
	registerKeyword("size_provinces", [this](std::istream& theStream) {
		const auto theSize = commonItems::getInt(theStream);
		if (theSize >= 0)
			sizeProvinces = static_cast<size_t>(theSize);
	});
	registerKeyword("rank", [this](std::istream& theStream) {
		rank = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CountryTierMapping::matchTier(const std::string& incRank,
	 const size_t incSize,
	 const std::optional<size_t> incProvinces) const
{
	// A link without a rank goes for any rank, but a link without any condition at all matches nothing.
	if (rank.empty() && !size && !sizeProvinces)
		return std::nullopt;
	if (!rank.empty() && incRank != rank)
		return std::nullopt;
	if (size && incSize > *size)
		return std::nullopt;
	// Countries without land of their own yet (secession nations) have no provinces to count.
	if (sizeProvinces && (!incProvinces || *incProvinces > *sizeProvinces))
		return std::nullopt;
	return name;
}
