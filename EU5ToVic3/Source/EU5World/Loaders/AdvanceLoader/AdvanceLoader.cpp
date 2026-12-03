#include "AdvanceLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <regex>
#include <sstream>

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

// What does this key do for a country? We only care whether it smells of war or of the economy. Everything else is society.
std::optional<std::string> categorizeKey(const std::string& key)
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

int parseAge(const std::string& ageName)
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
} // namespace

void EU5::AdvanceLoader::loadAdvances(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/advances"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << advances.size() << " advances loaded.";
}

void EU5::AdvanceLoader::loadAdvances(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::AdvanceLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& advanceName, std::istream& theStream) {
		const auto advanceBlob = commonItems::stringOfItem(theStream).getString();
		if (advanceBlob.find('{') == std::string::npos)
			return; // Not an advance. Variables (@x = 5) and junk.

		Advance advance;
		advance.name = advanceName;
		std::string declaredCategory;
		std::map<std::string, int> votes;

		commonItems::parser advanceParser;
		advanceParser.registerKeyword("age", [&advance](std::istream& stream) {
			advance.age = parseAge(commonItems::getString(stream));
		});
		advanceParser.registerKeyword("for", [&declaredCategory](std::istream& stream) {
			declaredCategory = commonItems::getString(stream);
		});
		advanceParser.registerRegex(commonItems::catchallRegex, [&votes](const std::string& key, std::istream& stream) {
			commonItems::ignoreItem(key, stream);
			if (const auto& category = categorizeKey(key); category)
				++votes[*category];
		});
		std::stringstream advanceStream(advanceBlob);
		advanceParser.parseStream(advanceStream);

		if (declaredCategory == "adm" || declaredCategory == "dip" || declaredCategory == "mil")
			advance.category = declaredCategory;
		else if (!votes.empty())
		{
			// Most votes win. In a draw, war comes before money. Society needs no votes, it's what's left over.
			const auto mil = votes.contains("mil") ? votes.at("mil") : 0;
			const auto dip = votes.contains("dip") ? votes.at("dip") : 0;
			advance.category = mil >= dip ? "mil" : "dip";
		}

		advances[advanceName] = advance; // Mods override.
	});
}

std::optional<EU5::Advance> EU5::AdvanceLoader::getAdvance(const std::string& name) const
{
	if (const auto& advance = advances.find(name); advance != advances.end())
		return advance->second;
	return std::nullopt;
}
