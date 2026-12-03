#include "outFlagDefinitions.h"
#include "CommonFunctions.h"
#include "Log.h"
#include <fstream>

namespace
{
void outFlagDefinition(std::ostream& output, const std::string& tag, const V3::Country& country)
{
	output << tag << " = {\n";
	for (const auto& [flagType, coaCode]: country.getFlags())
	{
		output << "\tflag_definition = {\n";
		output << "\t\tcoa = " << coaCode << "\n";
		output << "\t\tallow_overlord_canton = yes\n";
		output << "\t\tsubject_canton = " << coaCode << "\n";

		if (flagType == V3::FlagCrafter::Default)
		{
			output << "\t\tpriority = 1\n";
		}
		else if (flagType == V3::FlagCrafter::Republic)
		{
			output << "\t\tpriority = 10\n";
			output << "\t\ttrigger = { coa_def_republic_flag_trigger = yes }\n";
		}
		else if (flagType == V3::FlagCrafter::Monarchy)
		{
			output << "\t\tpriority = 10\n";
			output << "\t\ttrigger = { coa_def_monarchy_flag_trigger = yes }\n";
		}
		else if (flagType == V3::FlagCrafter::Theocracy)
		{
			output << "\t\tpriority = 20\n"; // A theocracy is a monarchy too, as far as Vic3's monarchy trigger knows.
			output << "\t\ttrigger = { coa_def_theocracy_flag_trigger = yes }\n";
		}
		else if (flagType == V3::FlagCrafter::Communist)
		{
			output << "\t\tpriority = 1500\n"; // Whatever else we are, communists first. Vic3's own say so.
			output << "\t\ttrigger = { coa_def_communist_flag_trigger = yes }\n";
		}
		else if (flagType == V3::FlagCrafter::Fascist)
		{
			output << "\t\tpriority = 1500\n";
			output << "\t\ttrigger = { coa_def_fascist_flag_trigger = yes }\n";
		}
		output << "\t}\n";
	}
	output << "}\n";
}
} // namespace

void OUT::outFlagDefinitions(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	for (const auto& [tag, country]: countries)
	{
		if (country->getFlags().empty())
			continue; // Vanilla flag.
		outFlagDefinition(output, tag, *country);
	}
}

void OUT::exportFlagDefinitions(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/flag_definitions");
	std::ofstream output("output" / outputName / "common/flag_definitions/99_converted_flag_definitions.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/flag_definitions/99_converted_flag_definitions.txt");
	output << commonItems::utf8BOM;
	outFlagDefinitions(output, countries);
	output.close();
}
