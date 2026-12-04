#include "FlagDefinition.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <regex>

EU5::FlagDefinition::FlagDefinition(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	triggerParser.clearRegisteredKeywords();
}

void EU5::FlagDefinition::registerKeys()
{
	registerKeyword("coa", [this](std::istream& theStream) {
		const auto value = commonItems::getString(theStream);
		if (value == "list")
			commonItems::parser::getNextTokenWithoutMatching(theStream); // coa = list "template_british_colonial_early_list"
		else
			coa = value;
	});
	registerKeyword("priority", [this](std::istream& theStream) {
		priority = commonItems::getInt(theStream);
	});
	registerKeyword("trigger", [this](std::istream& theStream) {
		triggerParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	triggerParser.registerRegex(commonItems::catchallRegex, [this](const std::string& condition, std::istream& theStream) {
		parser valueParser; // coa_def_republic_flag_trigger = yes is a lone value. A block is a condition we don't speak.
		valueParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		valueParser.parseStream(theStream);
		const auto& value = valueParser.getScalar();
		if (condition.starts_with("coa_def_") && (value == "yes" || value == "no"))
			conditions.emplace_back(condition, value == "yes");
		else
			understood = false;
	});
}

bool EU5::FlagDefinition::isValidFor(const CoAContext& context) const
{
	if (coa.empty() || !understood)
		return false;
	for (const auto& [condition, expected]: conditions)
	{
		const auto result = evaluateCondition(condition, context);
		if (!result || *result != expected)
			return false;
	}
	return true;
}

std::optional<bool> EU5::FlagDefinition::evaluateCondition(const std::string& condition, const CoAContext& context)
{
	// See main_menu/common/scripted_triggers/00_coa_triggers.txt. Ages are "this age or later".
	static const std::regex ageRegex(R"(coa_def_[a-z]+_age_(\d)_trigger)");
	if (std::smatch match; std::regex_match(condition, match, ageRegex))
		return context.age >= std::stoi(match[1].str());
	if (condition == "coa_def_date_after_1600")
		return context.currentDate > date("1600.1.1");
	if (condition == "coa_def_monarchy_trigger")
		return context.governmentType == "monarchy";
	if (condition == "coa_def_republic_trigger")
		return context.governmentType == "republic";
	if (condition == "coa_def_theocracy_trigger")
		return context.governmentType == "theocracy";
	if (condition == "coa_def_empire_trigger")
		return context.countryRank == "rank_empire";
	if (condition == "coa_def_kingdom_or_higher_trigger")
		return context.countryRank == "rank_kingdom" || context.countryRank == "rank_empire";
	if (condition == "coa_def_duchy_or_higher_trigger")
		return !context.countryRank.empty() && context.countryRank != "rank_county";
	return std::nullopt;
}
