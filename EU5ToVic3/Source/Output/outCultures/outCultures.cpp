#include "outCultures.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <fstream>
#include <ranges>

namespace
{
void outNames(std::ostream& output, const std::string& key, const std::set<std::string>& names)
{
	if (names.empty())
		return;
	output << "\t" << key << " = { ";
	for (const auto& name: names)
		output << name << " ";
	output << "}\n";
}

void copyFolder(const std::filesystem::path& source, const std::filesystem::path& target)
{
	if (!commonItems::DoesFolderExist(source))
	{
		Log(LogLevel::Warning) << "Can't find " << source.string() << ", not copying it.";
		return;
	}
	std::filesystem::create_directories(target);
	for (const auto& file: commonItems::GetAllFilesInFolder(source))
		std::filesystem::copy_file(source / file, target / file, std::filesystem::copy_options::overwrite_existing);
}
} // namespace

void OUT::outCulture(std::ostream& output, const mappers::CultureDef& culture)
{
	output << "REPLACE_OR_CREATE:" << culture.name << " = {\n";
	if (culture.color)
		output << "\tcolor " << *culture.color << "\n";
	if (!culture.religion.empty())
		output << "\treligion = \"" << culture.religion << "\"\n";
	if (!culture.language.empty())
		output << "\tlanguage = \"" << culture.language << "\"\n";
	if (!culture.heritage.empty())
		output << "\theritage = \"" << culture.heritage << "\"\n";
	if (!culture.traditions.empty())
	{
		output << "\ttraditions = { ";
		for (const auto& tradition: culture.traditions)
			output << tradition << " ";
		output << "}\n";
	}
	outNames(output, "male_common_first_names", culture.maleCommonFirstNames);
	outNames(output, "female_common_first_names", culture.femaleCommonFirstNames);
	outNames(output, "noble_last_names", culture.nobleLastNames);
	outNames(output, "common_last_names", culture.commonLastNames);
	outNames(output, "male_regal_first_names", culture.maleRegalFirstNames);
	outNames(output, "female_regal_first_names", culture.femaleRegalFirstNames);
	outNames(output, "regal_last_names", culture.regalLastNames);
	if (!culture.ethnicities.empty())
	{
		output << "\tethnicities = {\n";
		auto counter = 1;
		for (const auto& ethnicity: culture.ethnicities)
			output << "\t\t" << counter++ << " = " << ethnicity << "\n";
		output << "\t}\n";
	}
	if (!culture.graphics.empty())
		output << "\tgraphics = " << culture.graphics << "\n";
	output << "}\n\n";
}

void OUT::outCultureStaticModifiers(std::ostream& output, const mappers::CultureDef& culture)
{
	output << "REPLACE_OR_CREATE:" << culture.name << "_standard_of_living_modifier_positive = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_positive.dds\"\n";
	output << "\tstate_" << culture.name << "_standard_of_living_add = 1\n";
	output << "}\n";
	output << "REPLACE_OR_CREATE:" << culture.name << "_standard_of_living_modifier_negative = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_negative.dds\"\n";
	output << "\tstate_" << culture.name << "_standard_of_living_add = 1\n";
	output << "}\n\n";

	output << "REPLACE_OR_CREATE:" << culture.name << "_cultural_acceptance_modifier_positive = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_positive.dds\"\n";
	output << "\tcountry_" << culture.name << "_cultural_acceptance_add = 1\n";
	output << "}\n";
	output << "REPLACE_OR_CREATE:" << culture.name << "_cultural_acceptance_modifier_negative = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_negative.dds\"\n";
	output << "\tcountry_" << culture.name << "_cultural_acceptance_add = 1\n";
	output << "}\n\n";

	output << "REPLACE_OR_CREATE:" << culture.name << "_fervor_target_modifier_positive = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_positive.dds\"\n";
	output << "\tcountry_fervor_target_" << culture.name << "_add = 1\n";
	output << "}\n";
	output << "REPLACE_OR_CREATE:" << culture.name << "_fervor_target_modifier_negative = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_negative.dds\"\n";
	output << "\tcountry_fervor_target_" << culture.name << "_add = 1\n";
	output << "}\n\n";
}

void OUT::outCultureModifierTypeDefs(std::ostream& output, const mappers::CultureDef& culture)
{
	output << "REPLACE_OR_CREATE:state_" << culture.name << "_standard_of_living_add = {\n";
	output << "\tdecimals=1\n";
	output << "\tcolor=good\n";
	output << "\tgame_data={\n";
	output << "\t\tai_value=0\n";
	output << "\t}\n";
	output << "}\n\n";

	output << "REPLACE_OR_CREATE:country_" << culture.name << "_cultural_acceptance_add = {\n";
	output << "\tdecimals=1\n";
	output << "\tcolor=good\n";
	output << "\tgame_data={\n";
	output << "\t\tai_value=0\n";
	output << "\t}\n";
	output << "}\n\n";

	output << "REPLACE_OR_CREATE:country_fervor_target_" << culture.name << "_add = {\n";
	output << "\tdecimals=1\n";
	output << "\tcolor=good\n";
	output << "\tgame_data={\n";
	output << "\t\tai_value=0\n";
	output << "\t}\n";
	output << "}\n\n";
}

void OUT::exportCultures(const std::filesystem::path& outputName, const std::map<std::string, mappers::CultureDef>& cultures)
{
	std::filesystem::create_directories("output" / outputName / "common/cultures");
	std::filesystem::create_directories("output" / outputName / "common/static_modifiers");
	std::filesystem::create_directories("output" / outputName / "common/modifier_type_definitions");
	std::ofstream output("output" / outputName / "common/cultures/99_converted_cultures.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/cultures/99_converted_cultures.txt");
	std::ofstream outputCultureStatics("output" / outputName / "common/static_modifiers/99_converted_cultures_static_modifiers.txt");
	if (!outputCultureStatics.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/static_modifiers/99_converted_cultures_static_modifiers.txt");
	std::ofstream outputCultureModifierTypes("output" / outputName / "common/modifier_type_definitions/99_converted_cultures_modifier_type_defs.txt");
	if (!outputCultureModifierTypes.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/modifier_type_definitions/99_converted_cultures_modifier_type_defs.txt");

	output << commonItems::utf8BOM << "\n";
	outputCultureStatics << commonItems::utf8BOM << "\n";
	outputCultureModifierTypes << commonItems::utf8BOM << "\n";
	auto counter = 0;
	for (const auto& culture: cultures | std::views::values)
	{
		// Vanilla cultures stay as vanilla made them, statics and all. We write only those vanilla doesn't know: generated ones and
		// Decentralized World's.
		if (culture.skipExport)
			continue;
		outCulture(output, culture);
		outCultureStaticModifiers(outputCultureStatics, culture);
		outCultureModifierTypeDefs(outputCultureModifierTypes, culture);
		++counter;
	}
	output << "\n";
	output.close();
	outputCultureStatics << "\n";
	outputCultureStatics.close();
	outputCultureModifierTypes << "\n";
	outputCultureModifierTypes.close();
	Log(LogLevel::Info) << "<< " << counter << " cultures written.";

	// Copy over Decentralized World discrimination traits, which DW cultures need.
	copyFolder("configurables/decentralized_world/common/discrimination_traits", "output" / outputName / "common/discrimination_traits");
	copyFolder("configurables/decentralized_world/common/discrimination_trait_groups", "output" / outputName / "common/discrimination_trait_groups");
}
