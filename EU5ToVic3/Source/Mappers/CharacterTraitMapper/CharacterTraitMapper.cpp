#include "CharacterTraitMapper.h"
#include "AssignmentMapping.h"
#include "CharacterManager/EU5Character.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <cmath>
#include <ranges>

void mappers::CharacterTraitMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading character trait mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
}

void mappers::CharacterTraitMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CharacterTraitMapper::registerKeys()
{
	registerKeyword("personalities", [this](std::istream& theStream) {
		personalities = AssignmentMapping(theStream).getAssignments();
	});
	registerKeyword("conditions", [this](std::istream& theStream) {
		conditions = AssignmentMapping(theStream).getAssignments();
	});
	registerKeyword("global", [this](std::istream& theStream) {
		global = AssignmentMapping(theStream).getAssignments();
	});
	registerKeyword("admiral", [this](std::istream& theStream) {
		admirals.emplace_back(SkillMapping(theStream));
	});
	registerKeyword("general", [this](std::istream& theStream) {
		generals.emplace_back(SkillMapping(theStream));
	});
	registerKeyword("ruler", [this](std::istream& theStream) {
		rulers.emplace_back(SkillMapping(theStream));
	});
	registerKeyword("incompetency", [this](std::istream& theStream) {
		const auto incompetencyList = commonItems::getStrings(theStream);
		incompetencies.insert(incompetencyList.begin(), incompetencyList.end());
	});
	registerKeyword("veterancy", [this](std::istream& theStream) {
		const auto veterancyList = commonItems::getStrings(theStream);
		veterancies.insert(veterancyList.begin(), veterancyList.end());
	});
	registerKeyword("age", [this](std::istream& theStream) {
		const auto ageList = commonItems::getStrings(theStream);
		ageisms.insert(ageList.begin(), ageList.end());
	});
	registerKeyword("disorders", [this](std::istream& theStream) {
		const auto disorderList = commonItems::getStrings(theStream);
		disorders.insert(disorderList.begin(), disorderList.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CharacterTraitMapper::getPersonality(const std::string& eu5Trait) const
{
	if (personalities.contains(eu5Trait))
		return personalities.at(eu5Trait);
	return std::nullopt;
}

std::optional<std::string> mappers::CharacterTraitMapper::getCondition(const std::string& eu5Trait) const
{
	if (conditions.contains(eu5Trait))
		return conditions.at(eu5Trait);
	return std::nullopt;
}

std::set<std::string> mappers::CharacterTraitMapper::getSkillTraits(const EU5::Character& eu5Character, const bool asCommander) const
{
	// EU5 commanders have no fire, shock or maneuver like EU4 leaders. They have the same adm/dip/mil as rulers, 0-100, fractional.
	// So a general gets general skills from those, an admiral or explorer admiral skills, and anyone else ruler skills.
	std::set<std::string> traits;
	const auto adm = static_cast<int>(std::round(eu5Character.getADM()));
	const auto dip = static_cast<int>(std::round(eu5Character.getDIP()));
	const auto mil = static_cast<int>(std::round(eu5Character.getMIL()));
	const auto role = asCommander ? eu5Character.getCommanderRole() : std::string();
	auto leaderType = std::string("ruler");
	if (role == "general")
		leaderType = "general";
	else if (role == "admiral" || role == "explorer")
		leaderType = "admiral";
	if (const auto& traitMatch = matchLeaderSkill(leaderType, std::vector<int>{adm, dip, mil}); traitMatch)
		traits.emplace(*traitMatch);
	if (global.contains(role))
		traits.emplace(global.at(role));
	return traits;
}

std::optional<std::string> mappers::CharacterTraitMapper::matchLeaderSkill(const std::string& leaderType, const std::vector<int>& skills) const
{
	if (leaderType == "general")
		for (const auto& mapping: generals)
			if (const auto& match = mapping.matchTrait(skills); match)
				return match;
	if (leaderType == "admiral")
		for (const auto& mapping: admirals)
			if (const auto& match = mapping.matchTrait(skills); match)
				return match;
	if (leaderType == "ruler")
		for (const auto& mapping: rulers)
			if (const auto& match = mapping.matchTrait(skills); match)
				return match;
	return std::nullopt;
}

std::string mappers::CharacterTraitMapper::getGratisIncompetency(int seed) const
{
	if (incompetencies.empty())
		return {}; // An empty list in the file. Nothing to hand out.
	auto pos = seed;
	if (pos < 0)
		pos = 0;
	if (pos >= static_cast<int>(incompetencies.size()))
		pos = pos % static_cast<int>(incompetencies.size());
	return *std::next(incompetencies.begin(), pos);
}

std::string mappers::CharacterTraitMapper::getGratisVeterancy(int seed) const
{
	if (veterancies.empty())
		return {}; // An empty list in the file. Nothing to hand out.
	auto pos = seed;
	if (pos < 0)
		pos = 0;
	if (pos >= static_cast<int>(veterancies.size()))
		pos = pos % static_cast<int>(veterancies.size());
	return *std::next(veterancies.begin(), pos);
}

std::string mappers::CharacterTraitMapper::getGratisAgeism(int seed) const
{
	if (ageisms.empty())
		return {}; // An empty list in the file. Nothing to hand out.
	auto pos = seed;
	if (pos < 0)
		pos = 0;
	if (pos >= static_cast<int>(ageisms.size()))
		pos = pos % static_cast<int>(ageisms.size());
	return *std::next(ageisms.begin(), pos);
}

std::string mappers::CharacterTraitMapper::getGratisDisorder(int seed) const
{
	if (disorders.empty())
		return {}; // An empty list in the file. Nothing to hand out.
	auto pos = seed;
	if (pos < 0)
		pos = 0;
	if (pos >= static_cast<int>(disorders.size()))
		pos = pos % static_cast<int>(disorders.size());
	return *std::next(disorders.begin(), pos);
}
