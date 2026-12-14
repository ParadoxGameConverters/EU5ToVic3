#include "AdvanceEntry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <regex>

namespace
{
bool startsWithAnyOf(const std::string& key, const std::vector<std::string>& prefixes)
{
	return std::ranges::any_of(prefixes, [&key](const std::string& prefix) {
		return key.starts_with(prefix);
	});
}

bool containsAnyOf(const std::string& key, const std::vector<std::string>& fragments)
{
	return std::ranges::any_of(fragments, [&key](const std::string& fragment) {
		return key.find(fragment) != std::string::npos;
	});
}
} // namespace

// What does this key do for a country? We only care whether it smells of war or of the economy. Everything else is society.
std::optional<std::string> EU5::AdvanceEntry::categorizeKey(const std::string& key)
{
	static const std::vector<std::string> militaryPrefixes =
		 {"unlock_unit", "unlock_levy", "army_", "navy_", "naval_", "land_", "fort_", "siege", "discipline", "global_manpower", "global_sailors"};
	static const std::vector<std::string> militaryFragments = {"morale", "regiment", "_ship", "artillery", "infantry", "cavalry", "flagship"};
	static const std::vector<std::string> productionPrefixes = {"unlock_building", "unlock_production_method", "unlock_road", "global_production"};
	static const std::vector<std::string> productionFragments =
		 {"trade", "merchant", "export", "build", "food", "prosperity", "development", "goods", "raw_material", "market", "_output", "_input"};

	if (startsWithAnyOf(key, militaryPrefixes) || containsAnyOf(key, militaryFragments))
		return "mil";
	if (startsWithAnyOf(key, productionPrefixes) || containsAnyOf(key, productionFragments))
		return "dip";
	return std::nullopt;
}

int EU5::AdvanceEntry::parseAge(const std::string& ageName)
{
	// age_1_traditions, age_2_renaissance... Mods may add their own, so we read the number rather than the name.
	static const std::regex agePattern(R"(age_(\d+))");
	if (std::smatch match; std::regex_search(ageName, match, agePattern))
		try
		{
			const auto age = std::stoi(match[1].str());
			if (age >= 1)
				return age;
		}
		catch (std::exception&)
		{
		}
	return 1; // An advance of no particular age is as old as can be.
}

EU5::AdvanceEntry::AdvanceEntry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::AdvanceEntry::registerKeys()
{
	registerKeyword("age", [this](std::istream& theStream) {
		age = parseAge(commonItems::getString(theStream));
	});
	registerKeyword("for", [this](std::istream& theStream) {
		declaredCategory = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		commonItems::ignoreItem(key, theStream);
		if (const auto& category = categorizeKey(key); category)
			++votes[*category];
	});
}

std::string EU5::AdvanceEntry::getCategory() const
{
	if (declaredCategory == "adm" || declaredCategory == "dip" || declaredCategory == "mil")
		return declaredCategory;
	if (votes.empty())
		return "adm"; // Society needs no votes, it's what's left over.

	// Most votes win. In a draw, war comes before money.
	const auto mil = votes.contains("mil") ? votes.at("mil") : 0;
	const auto dip = votes.contains("dip") ? votes.at("dip") : 0;
	return mil >= dip ? "mil" : "dip";
}
