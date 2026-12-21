#include "DiplomaticMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>

void mappers::DiplomaticMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing Diplomatic Mapping Rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	lawSwapParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << agreementTypes.size() + relationshipBoosts.size() << " categories.";
}

void mappers::DiplomaticMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	lawSwapParser.clearRegisteredKeywords();
}

void mappers::DiplomaticMapper::registerKeys()
{
	registerKeyword("ignore", [this](std::istream& theStream) {
		for (const auto& agreement: commonItems::getStrings(theStream))
			ignoredAgreements.emplace(agreement);
	});
	registerKeyword("unrecognized_overlords", [this](std::istream& theStream) {
		unrecognizedOverlordTypes = commonItems::assignments(theStream).getAssignments();
	});
	registerKeyword("other_overlords", [this](std::istream& theStream) {
		otherOverlordTypes = commonItems::assignments(theStream).getAssignments();
	});
	registerKeyword("article_strength", [this](std::istream& theStream) {
		articleStrength = commonItems::getStrings(theStream);
	});
	registerKeyword("subject_law_swaps", [this](std::istream& theStream) {
		lawSwapParser.parseStream(theStream);
	});
	registerKeyword("delete_subject_ruler", [this](std::istream& theStream) {
		for (const auto& type: commonItems::getStrings(theStream))
			subjectRulersDeleted.emplace(type);
	});
	lawSwapParser.registerRegex(commonItems::catchallRegex, [this](const std::string& type, std::istream& theStream) {
		subjectLawSwaps[type] = commonItems::assignments(theStream).getAssignments();
	});
	registerRegex(R"([-+\d]+)", [this](const std::string& boostValue, std::istream& theStream) {
		try
		{
			int boost = std::stoi(boostValue);
			const auto theList = commonItems::getStrings(theStream);
			relationshipBoosts.emplace(boost, std::set<std::string>{});
			relationshipBoosts.at(boost).insert(theList.begin(), theList.end());
		}
		catch (std::exception& e)
		{
			Log(LogLevel::Error) << "Broken boost value inside diplomatic map: " << boostValue << " - " << e.what();
		}
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& agreementType, std::istream& theStream) {
		const auto theList = commonItems::getStrings(theStream);
		agreementTypes.emplace(agreementType, std::set<std::string>{});
		agreementTypes.at(agreementType).insert(theList.begin(), theList.end());
	});
}

std::optional<std::string> mappers::DiplomaticMapper::getAgreementType(const std::string& agreement) const
{
	for (const auto& [type, agreements]: agreementTypes)
		if (agreements.contains(agreement))
			return type;
	return std::nullopt;
}

int mappers::DiplomaticMapper::getRelationshipBoost(const std::string& agreement) const
{
	for (const auto& [boost, agreements]: relationshipBoosts)
		if (agreements.contains(agreement))
			return boost;
	return 0;
}

bool mappers::DiplomaticMapper::isKnown(const std::string& agreement) const
{
	if (ignoredAgreements.contains(agreement) || getAgreementType(agreement))
		return true;
	for (const auto& agreements: relationshipBoosts | std::views::values)
		if (agreements.contains(agreement))
			return true;
	return false;
}

std::string mappers::DiplomaticMapper::fitSubjectType(const std::string& type, const bool unrecognizedOverlord) const
{
	const auto& swaps = unrecognizedOverlord ? unrecognizedOverlordTypes : otherOverlordTypes;
	if (const auto& swapItr = swaps.find(type); swapItr != swaps.end())
		return swapItr->second;
	return type;
}

int mappers::DiplomaticMapper::getArticleStrength(const std::string& article) const
{
	return static_cast<int>(std::distance(articleStrength.begin(), std::ranges::find(articleStrength, article)));
}

std::map<std::string, std::string> mappers::DiplomaticMapper::getSubjectLawSwaps(const std::string& type) const
{
	if (const auto& swapItr = subjectLawSwaps.find(type); swapItr != subjectLawSwaps.end())
		return swapItr->second;
	return {};
}
