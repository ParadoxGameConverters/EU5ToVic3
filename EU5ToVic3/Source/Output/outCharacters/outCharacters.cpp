#include "outCharacters.h"
#include "CommonFunctions.h"
#include "outLocalizations/outLocalizations.h"
#include <fstream>
#include <ranges>

namespace
{
void outCharacterRoles(std::ostream& output, const V3::Character& character)
{
	if (character.ruler)
		output << "\t\t\truler = yes\n";
	if (character.heir)
		output << "\t\t\their = yes\n";
	if (character.igLeader)
		output << "\t\t\tig_leader = yes\n";
	if (character.general)
		output << "\t\t\tis_general = yes\n";
	if (character.admiral)
		output << "\t\t\tis_admiral = yes\n";
	if (!character.commanderRank.empty())
		output << "\t\t\tcommander_rank = " << character.commanderRank << "\n";
	if (character.female)
		output << "\t\t\tfemale = yes\n";
}

void outCharacterTraitsAndMarriage(std::ostream& output, const V3::Character& character)
{
	if (!character.traits.empty())
	{
		output << "\t\t\ttraits = {\n\t\t\t\t";
		for (const auto& trait: character.traits)
			output << trait << " ";
		output << "\n\t\t\t}\n";
	}
	if (character.married)
	{
		output << "\t\t\ton_created = {\n";
		output << "\t\t\t\tset_variable = is_married\n";
		output << "\t\t\t}\n";
	}
}
} // namespace

void OUT::outCharacter(std::ostream& output, const V3::Character& character)
{
	output << "\t\tcreate_character = {\n";
	if (!character.firstName.empty())
		output << "\t\t\tfirst_name = " << character.firstName << "\n";
	if (!character.lastName.empty())
		output << "\t\t\tlast_name = " << character.lastName << "\n";
	outCharacterRoles(output, character);
	if (!character.interestGroup.empty())
		output << "\t\t\tinterest_group = " << character.interestGroup << "\n";
	if (!character.culture.empty())
		output << "\t\t\tculture = cu:" << character.culture << "\n";
	if (!character.religion.empty())
		output << "\t\t\treligion = rel:" << character.religion << "\n";
	if (character.birthDate != date(1, 1, 1))
		output << "\t\t\tbirth_date = " << character.birthDate << "\n";
	outCharacterTraitsAndMarriage(output, character);
	output << "\t\t}\n";
}

void OUT::outCharacterLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs)
{
	std::set<std::string> exportedKeys;
	for (const auto& country: countries | std::views::values)
		for (const auto& character: country->getProcessedData().characters)
			for (const auto& [key, locs]: character.localizations)
			{
				if (knownLocs.getLocMapForKey(key) || exportedKeys.contains(key))
					continue;
				// Our language, or english should EU5 have no text in ours.
				if (locs.contains(language))
					output << " " << key << ": \"" << locs.at(language) << "\"\n";
				else if (locs.contains("english"))
					output << " " << key << ": \"" << locs.at("english") << "\"\n";
				else
					continue;
				exportedKeys.emplace(key);
			}
}

void OUT::exportCharacters(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/history/characters");
	for (const auto& [tag, country]: countries)
	{
		if (country->getSubStates().empty() || country->getProcessedData().characters.empty())
			continue;

		std::ofstream output("output" / outputName / "common/history/characters" / ("99_converted_" + tag + ".txt"));
		if (!output.is_open())
			throw std::runtime_error("Could not create " + outputName.string() + "/common/history/characters/99_converted_" + tag + ".txt");

		output << commonItems::utf8BOM << "CHARACTERS = {\n";
		output << "\tc:" << tag << " ?= {\n";
		for (const auto& character: country->getProcessedData().characters)
			outCharacter(output, character);
		output << "\t}\n";
		output << "}\n";
		output.close();
	}
}

void OUT::exportCharacterLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& language: knownVic3Localizations)
	{
		const auto folder = "output" / outputName / "localization" / language / "replace";
		std::filesystem::create_directories(folder);
		std::ofstream output(folder / ("99_converted_characters_l_" + language + ".yml"));
		if (!output.is_open())
			throw std::runtime_error("Could not create " + (folder / ("99_converted_characters_l_" + language + ".yml")).string());
		output << commonItems::utf8BOM << "l_" << language << ":\n";
		outCharacterLocs(output, language, countries, knownLocs);
		output.close();
	}
}
