#include "CountryTierMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CountryTierMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing country tier mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::CountryTierMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryTierMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& tierName, std::istream& theStream) {
		const auto mapping = CountryTierMapping(theStream, tierName);
		mappings.emplace_back(mapping);
	});
}

std::optional<std::string> mappers::CountryTierMapper::matchCountryTier(const std::string& rank, const size_t size, const std::optional<size_t> provinces) const
{
	for (const auto& mapping: mappings)
		if (const auto& match = mapping.matchTier(rank, size, provinces); match)
			return *match;
	return std::nullopt;
}
