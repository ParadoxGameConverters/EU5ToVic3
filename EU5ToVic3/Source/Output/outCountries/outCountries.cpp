#include "outCountries.h"
#include "ClayManager/State/SubState.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "ScriptValue.h"
#include <cmath>
#include <fstream>
#include <ranges>

namespace
{
void outUnitColors(std::ostream& output, const V3::ProcessedData& data)
{
	if (data.primaryUnitColor)
		output << "\tprimary_unit_color " << *data.primaryUnitColor << "\n";
	if (data.secondaryUnitColor)
		output << "\tsecondary_unit_color " << *data.secondaryUnitColor << "\n";
	if (data.tertiaryUnitColor)
		output << "\ttertiary_unit_color " << *data.tertiaryUnitColor << "\n";
}

void outPrestigeModifier(std::ostream& output, const double prestige)
{
	output << "\t\tadd_modifier = {\n";
	output << "\t\t\tname = " << (prestige > 0 ? "converted_eu5_prestige_positive" : "converted_eu5_prestige_negative") << "\n";
	output << "\t\t\tdays = normal_modifier_time\n";
	output << "\t\t\tis_decaying = yes\n";
	output << "\t\t\tmultiplier = " << helpers::formatScriptValue(std::abs(prestige)) << "\n";
	output << "\t\t}\n";
}

void outIGIdeologyModifiers(std::ostream& output, const std::map<std::string, mappers::IGIdeologyMod>& igIdeologyModifiers)
{
	for (const auto& [ig, modifier]: igIdeologyModifiers)
	{
		if (modifier.addedIdeologies.empty() && modifier.removedIdeologies.empty())
			continue;
		output << "\t\tig:" << ig << " ?= {\n";
		for (const auto& ideology: modifier.removedIdeologies)
			output << "\t\t\tremove_ideology = " << ideology << "\n";
		for (const auto& ideology: modifier.addedIdeologies)
			output << "\t\t\tadd_ideology = " << ideology << "\n";
		output << "\t\t}\n";
	}
}
} // namespace

void OUT::outCommonCountry(std::ostream& output, const V3::Country& country)
{
	// common/country_definitions is in replace_paths, so every country we know of gets a definition here, landed or not.
	// Formables, releasables and events may refer to any of them.
	output << "REPLACE_OR_CREATE:" << country.getTag() << " ?= {\n";

	const auto& data = country.getProcessedData();
	if (data.color)
		output << "\tcolor " << *data.color << "\n";
	outUnitColors(output, data);
	if (!data.type.empty())
		output << "\tcountry_type = " << data.type << "\n";
	if (!data.tier.empty())
		output << "\ttier = " << data.tier << "\n";
	if (!data.cultures.empty())
	{
		output << "\tcultures = { ";
		for (const auto& culture: data.cultures)
			output << culture << " ";
		output << "}\n";
	}
	if (!data.religion.empty())
		output << "\treligion = " << data.religion << "\n";
	if (!data.capitalStateName.empty())
		output << "\tcapital = " << data.capitalStateName << "\n";
	if (data.is_named_from_capital)
		output << "\tis_named_from_capital = yes\n";
	if (!data.socialHierarchy.empty())
		output << "\tsocial_hierarchy = " << data.socialHierarchy << "\n";

	output << "}\n\n";
}

void OUT::outHistoryCountry(std::ostream& output, const V3::Country& country)
{
	// ?= so that a country that didn't make it onto the map (Vic3 kills landless countries at start) doesn't break the file.
	output << "\tc:" << country.getTag() << " ?= {\n";
	for (const auto& tech: country.getProcessedData().techs)
		output << "\t\tadd_technology_researched = " << tech << "\n";
	for (const auto& effect: country.getProcessedData().effects)
		output << "\t\t" << effect << " = yes\n";
	for (const auto& law: country.getProcessedData().laws)
		output << "\t\tactivate_law = law_type:" << law << "\n";
	const auto& ideaEffect = country.getProcessedData().ideaEffect;
	if (!ideaEffect.rulingInterestGroups.empty())
	{
		output << "\t\tset_ruling_interest_groups = {\n\t\t\t";
		for (const auto& ig: ideaEffect.rulingInterestGroups)
			output << ig << " ";
		output << "\n\t\t}\n";
	}
	for (const auto& element: country.getProcessedData().vanillaHistoryElements)
		output << "\t\t" << element << "\n";
	for (const auto& [institution, level]: country.getProcessedData().institutions)
	{
		output << "\t\tset_institution_investment_level = {\n";
		output << "\t\t\tinstitution = " << institution << "\n";
		output << "\t\t\tlevel = " << level << "\n";
		output << "\t\t}\n";
	}
	// EU5 prestige fades over 5 years like any of Vic3's own glories. A modifier per sign, so the icon tells which way it goes.
	if (const auto prestige = country.getProcessedData().prestige; std::abs(prestige) >= 0.01)
		outPrestigeModifier(output, prestige);
	outIGIdeologyModifiers(output, country.getProcessedData().igIdeologyModifiers);
	output << "\t}\n";
}

void OUT::outHistoryPopulation(std::ostream& output, const V3::Country& country)
{
	output << "\tc:" << country.getTag() << " ?= {\n";
	for (const auto& effect: country.getProcessedData().populationEffects)
		output << "\t\t" << effect << " = yes\n";
	for (const auto& element: country.getProcessedData().vanillaPopulationElements)
		output << "\t\t" << element << "\n";
	output << "\t}\n";
}

void OUT::outReleasableCountry(std::ostream& output, const V3::Country& country)
{
	output << "REPLACE_OR_CREATE:" << country.getTag() << " ?= {\n";
	output << "\tprovinces = { ";
	for (const auto& province: country.getUnownedProvinces())
		output << province << " ";
	output << "}\n";
	output << "\tai_will_do = { always = no }\n";
	output << "}\n\n";
}

void OUT::exportCommonCountries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/country_definitions");
	std::ofstream output("output" / outputName / "common/country_definitions/99_converted_countries.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/country_definitions/99_converted_countries.txt");

	output << commonItems::utf8BOM;
	for (const auto& country: countries | std::views::values)
		outCommonCountry(output, *country);
	output.close();
}

void OUT::exportHistoryCountries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/history/countries");
	std::ofstream output("output" / outputName / "common/history/countries/99_converted_countries.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/history/countries/99_converted_countries.txt");

	output << commonItems::utf8BOM << "COUNTRIES = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getSubStates().empty())
			outHistoryCountry(output, *country);
	output << "}\n";
	output.close();
}

void OUT::outHistoryTreasury(std::ostream& output, const V3::Country& country)
{
	output << "\tc:" << country.getTag() << " ?= {\n";
	output << "\t\tadd_treasury = {\n";
	output << "\t\t\tvalue = yearly_gross_income\n";
	output << "\t\t\tmultiply = " << helpers::formatScriptValue(country.getProcessedData().treasuryYears) << "\n";
	output << "\t\t}\n";
	output << "\t}\n";
}

void OUT::exportHistoryTreasuries(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	// Global history runs last, once buildings and pops are in and a country has an income to measure the treasury by. Vanilla does
	// the same for its Haitian and Latin American debts.
	std::filesystem::create_directories("output" / outputName / "common/history/global");
	std::ofstream output("output" / outputName / "common/history/global/99_converted_treasuries.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/history/global/99_converted_treasuries.txt");

	output << commonItems::utf8BOM << "GLOBAL = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getSubStates().empty() && std::abs(country->getProcessedData().treasuryYears) >= 0.01)
			outHistoryTreasury(output, *country);
	output << "}\n";
	output.close();
}

void OUT::exportHistoryPopulations(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/history/population");
	std::ofstream output("output" / outputName / "common/history/population/99_converted_countries.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/history/population/99_converted_countries.txt");

	output << commonItems::utf8BOM << "POPULATION = {\n";
	for (const auto& country: countries | std::views::values)
		if (!country->getSubStates().empty() &&
			 (!country->getProcessedData().populationEffects.empty() || !country->getProcessedData().vanillaPopulationElements.empty()))
			outHistoryPopulation(output, *country);
	output << "}\n";
	output.close();
}

void OUT::outStartingLiteracy(std::ostream& output, const V3::Country& country)
{
	for (const auto& effect: country.getProcessedData().populationEffects)
		if (effect.contains("literacy"))
			output << "\t\tc:" << country.getTag() << " ?= { " << effect << " = yes }\n";
}

void OUT::exportStartingLiteracies(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	// The literacy set in population history doesn't last: in a Vic3 1.15.3 save of the very first day, pops already have what their
	// schools give them, and next to none without schools. So we set it again once the game has started, for every country with a
	// literacy effect, landless ones too, as ?= skips whoever isn't there.
	// Wealth doesn't last either, but that one we leave to the game. It works wealth out from what pops earn, and pops set above that
	// fall back within months: with wealth set here as well, the 1828 save had 65 million radicals by July instead of 37.
	std::filesystem::create_directories("output" / outputName / "common/on_actions");
	std::ofstream output("output" / outputName / "common/on_actions/99_converted_literacy.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/on_actions/99_converted_literacy.txt");

	// Vanilla's on_action has an effect block, and there can be only one, so ours hangs off it as an on_action of its own.
	output << commonItems::utf8BOM << "on_game_started_after_lobby = {\n\ton_actions = { converter_set_starting_literacy }\n}\n\n";
	output << "converter_set_starting_literacy = {\n\teffect = {\n";
	for (const auto& country: countries | std::views::values)
		outStartingLiteracy(output, *country);
	output << "\t}\n}\n";
	output.close();
}

void OUT::exportReleasables(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/country_creation");
	std::ofstream output("output" / outputName / "common/country_creation/99_converted_releasables.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/country_creation/99_converted_releasables.txt");

	output << commonItems::utf8BOM;
	for (const auto& country: countries | std::views::values)
		if (country->getSubStates().empty() && !country->getUnownedProvinces().empty())
			outReleasableCountry(output, *country);
	output.close();
}

void OUT::outMajorFormable(std::ostream& output, const std::string& tag, const V3::MajorFormablesEntry& formable)
{
	output << tag << " = {\n";
	if (!formable.getStates().empty())
	{
		output << "\tstates = { ";
		for (const auto& state: formable.getStates())
			output << state << " ";
		output << "}\n";
	}
	else if (!formable.getGeographicRegion().empty())
		output << "\tgeographic_region = " << formable.getGeographicRegion() << "\n";
	else if (formable.usesCultureStates())
		output << "\tuse_culture_states = yes\n";
	for (const auto& stanza: formable.getStanzas())
		output << "\t" << stanza << "\n";
	if (!formable.getPossible().empty())
		output << "\tpossible " << formable.getAlteredPossible() << "\n";
	output << "}\n\n";
}

void OUT::exportMajorFormables(const std::filesystem::path& outputName, const std::map<std::string, V3::MajorFormablesEntry>& formables)
{
	// Same name as vanilla's, so ours replaces it whole.
	if (formables.empty())
		return;
	std::filesystem::create_directories("output" / outputName / "common/country_formation");
	std::ofstream output("output" / outputName / "common/country_formation/00_major_formables.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/country_formation/00_major_formables.txt");

	output << commonItems::utf8BOM;
	for (const auto& [tag, formable]: formables)
		outMajorFormable(output, tag, formable);
	output.close();
}

void OUT::outColonialRenameDecision(std::ostream& output, const std::string& tag, const std::string& colonialTag)
{
	// A renamed colony kept its name and tag under its overlord. Once free, it may take up the colonial tag that was set aside for it.
	output << "converted_" << tag << "_becomes_" << colonialTag << "_decision = {\n";
	output << "\tis_shown = {\n";
	output << "\t\texists = c:" << tag << "\n";
	output << "\t\tc:" << tag << " ?= THIS\n";
	output << "\t\tNOT = { exists = c:" << colonialTag << " }\n"; // someone else got there first.
	output << "\t}\n";
	output << "\tpossible = {\n";
	output << "\t\tis_subject = no\n";
	output << "\t}\n";
	output << "\twhen_taken = {\n";
	output << "\t\tchange_tag = " << colonialTag << "\n";
	output << "\t}\n";
	output << "\tai_chance = {\n";
	output << "\t\tvalue = 1\n"; // AI colonies too: historical tags bring vanilla flavor, and HoI4 converters know them.
	output << "\t}\n";
	output << "}\n\n";
}

void OUT::exportColonialRenameDecisions(const std::filesystem::path& outputName, const std::map<std::string, std::string>& colonialRenames)
{
	if (colonialRenames.empty())
		return;
	std::filesystem::create_directories("output" / outputName / "common/decisions");
	std::ofstream output("output" / outputName / "common/decisions/converted_colonial_renames.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/decisions/converted_colonial_renames.txt");

	output << commonItems::utf8BOM;
	for (const auto& [tag, colonialTag]: colonialRenames)
		outColonialRenameDecision(output, tag, colonialTag);
	output.close();
}
