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
	registerKeyword("revolt", [this](std::istream& theStream) {
		revoltPlay = commonItems::getString(theStream);
	});
	registerKeyword("subject_plays", [this](std::istream& theStream) {
		for (const auto& play: commonItems::getStrings(theStream))
			subjectPlays.emplace(play);
	});
	registerKeyword("overlord_plays", [this](std::istream& theStream) {
		for (const auto& play: commonItems::getStrings(theStream))
			overlordPlays.emplace(play);
	});
	registerKeyword("subjugation_plays", [this](std::istream& theStream) {
		for (const auto& play: commonItems::getStrings(theStream))
			subjugationPlays.emplace(play);
	});
	registerKeyword("unrecognized_initiators", [this](std::istream& theStream) {
		unrecognizedInitiatorPlays = commonItems::assignments(theStream).getAssignments();
	});
	registerKeyword("other_initiators", [this](std::istream& theStream) {
		otherInitiatorPlays = commonItems::assignments(theStream).getAssignments();
	});
	registerKeyword("claimed_capital", [this](std::istream& theStream) {
		claimedCapitalPlays = commonItems::assignments(theStream).getAssignments();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CasusBelliMapper::getDiplomaticPlay(const std::string& casusBelli) const
{
	if (const auto& itr = casusBelliToPlay.find(casusBelli); itr != casusBelliToPlay.end())
		return itr->second;
	return std::nullopt;
}

std::string mappers::CasusBelliMapper::fitToInitiator(const std::string& play, const bool unrecognizedInitiator) const
{
	const auto& swaps = unrecognizedInitiator ? unrecognizedInitiatorPlays : otherInitiatorPlays;
	if (const auto& swapItr = swaps.find(play); swapItr != swaps.end())
		return swapItr->second;
	return play;
}

std::optional<std::string> mappers::CasusBelliMapper::getClaimedCapitalPlay(const std::string& play) const
{
	if (const auto& playItr = claimedCapitalPlays.find(play); playItr != claimedCapitalPlays.end())
		return playItr->second;
	return std::nullopt;
}
