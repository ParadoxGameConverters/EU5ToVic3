#include "CasusBelliMapper.h"
#include "CasusBelliMapping.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CasusBelliMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing casus belli mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	if (fallback.empty())
		throw std::runtime_error(filePath.string() + " has no fallback diplomatic play.");
	Log(LogLevel::Info) << "<> " << casusBelliToPlay.size() << " casus belli mapped.";
}

void mappers::CasusBelliMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CasusBelliMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const CasusBelliMapping mapping(theStream);
		if (mapping.getDiplomaticPlay().empty())
			return;
		for (const auto& casusBelli: mapping.getCasusBelli())
			casusBelliToPlay.emplace(casusBelli, mapping.getDiplomaticPlay()); // First one wins.
	});
	registerKeyword("fallback", [this](std::istream& theStream) {
		fallback = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CasusBelliMapper::getDiplomaticPlay(const std::string& casusBelli) const
{
	if (const auto& itr = casusBelliToPlay.find(casusBelli); itr != casusBelliToPlay.end())
		return itr->second;
	return std::nullopt;
}
