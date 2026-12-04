#include "outReligions.h"
#include "CommonFunctions.h"
#include "Log.h"
#include <fstream>
#include <ranges>

void OUT::outReligion(std::ostream& output, const mappers::ReligionDef& religion)
{
	output << "REPLACE_OR_CREATE:" << religion.name << " = {\n";
	if (!religion.texture.empty())
		output << "\ticon = \"" << religion.texture << "\"\n";
	else // Hardcoding *something* that exists. Vic3 has no pagan.dds.
		output << "\ticon = \"gfx/interface/icons/religion_icons/animist.dds\"\n";
	if (!religion.heritage.empty())
		output << "\theritage = \"" << religion.heritage << "\"\n";
	else // Hardcoding *something*
		output << "\theritage = \"heritage_indigenous\"\n";
	if (religion.color)
		output << "\tcolor " << *religion.color << "\n";
	if (!religion.taboos.empty())
	{
		output << "\ttaboos = { ";
		for (const auto& taboo: religion.taboos)
			output << taboo << " ";
		output << "}\n";
	}
	output << "}\n";
}

void OUT::outReligionStaticModifiers(std::ostream& output, const mappers::ReligionDef& religion)
{
	output << "REPLACE_OR_CREATE:" << religion.name << "_standard_of_living_modifier_positive = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_positive.dds\"\n";
	output << "\tstate_" << religion.name << "_standard_of_living_add = 1\n";
	output << "}\n";
	output << "REPLACE_OR_CREATE:" << religion.name << "_standard_of_living_modifier_negative = {\n";
	output << "\ticon = \"gfx/interface/icons/timed_modifier_icons/modifier_flag_negative.dds\"\n";
	output << "\tstate_" << religion.name << "_standard_of_living_add = 1\n";
	output << "}\n\n";
}

void OUT::outReligionModifierTypeDefs(std::ostream& output, const mappers::ReligionDef& religion)
{
	output << "REPLACE_OR_CREATE:state_" << religion.name << "_standard_of_living_add = {\n";
	output << "\tdecimals=1\n";
	output << "\tcolor=good\n";
	output << "\tgame_data={\n";
	output << "\t\tai_value=0\n";
	output << "\t}\n";
	output << "}\n\n";
}

void OUT::exportReligions(const std::filesystem::path& outputName, const std::map<std::string, mappers::ReligionDef>& religions)
{
	std::filesystem::create_directories("output" / outputName / "common/religions");
	std::filesystem::create_directories("output" / outputName / "common/static_modifiers");
	std::filesystem::create_directories("output" / outputName / "common/modifier_type_definitions");
	std::ofstream outputReligion("output" / outputName / "common/religions/99_converted_religions.txt");
	if (!outputReligion.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/religions/99_converted_religions.txt");
	std::ofstream outputReligionStatics("output" / outputName / "common/static_modifiers/99_converted_religions_static_modifiers.txt");
	if (!outputReligionStatics.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/static_modifiers/99_converted_religions_static_modifiers.txt");
	std::ofstream outputReligionModifierTypes("output" / outputName / "common/modifier_type_definitions/99_converted_religions_modifier_type_defs.txt");
	if (!outputReligionModifierTypes.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/modifier_type_definitions/99_converted_religions_modifier_type_defs.txt");

	outputReligion << commonItems::utf8BOM << "\n";
	outputReligionStatics << commonItems::utf8BOM << "\n";
	outputReligionModifierTypes << commonItems::utf8BOM << "\n";
	auto counter = 0;
	for (const auto& religion: religions | std::views::values)
	{
		// Vanilla religions (and blankMod's placeholders) are in the game already, statics and all.
		if (religion.skipExport)
			continue;
		outReligion(outputReligion, religion);
		outReligionStaticModifiers(outputReligionStatics, religion);
		outReligionModifierTypeDefs(outputReligionModifierTypes, religion);
		++counter;
	}
	outputReligion << "\n";
	outputReligion.close();
	outputReligionStatics << "\n";
	outputReligionStatics.close();
	outputReligionModifierTypes << "\n";
	outputReligionModifierTypes.close();
	Log(LogLevel::Info) << "<< " << counter << " religions written.";
}
