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
	registerKeyword("rank", [this](std::istream& theStream) {
		rank = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CountryTierMapping::matchTier(const std::string& incRank, const size_t incSize) const
{
	if (rank.empty() || incRank != rank)
		return std::nullopt;
	if (size && incSize > *size)
		return std::nullopt;
	return name;
}
