#include "outSecretGoals.h"
#include "CommonFunctions.h"
#include <fstream>
#include <ranges>

void OUT::outSecretGoals(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	output << "AI = {\n";
	for (const auto& country: countries | std::views::values)
	{
		if (country->getProcessedData().targetSecretGoals.empty())
			continue;

		// Both sides may be gone by game start (Vic3 kills landless countries), so we ask before we point.
		output << "\tc:" << country->getTag() << " ?= {\n";
		for (const auto& [target, goal]: country->getProcessedData().targetSecretGoals)
		{
			output << "\t\tif = {\n";
			output << "\t\t\tlimit = { exists = c:" << target << " }\n";
			output << "\t\t\tset_secret_goal = {\n";
			output << "\t\t\t\tcountry = c:" << target << "\n";
			output << "\t\t\t\tsecret_goal = " << goal << "\n";
			output << "\t\t\t}\n";
			output << "\t\t}\n";
		}

		output << "\t}\n";
	}
	output << "}\n";
}

void OUT::exportSecretGoals(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	std::filesystem::create_directories("output" / outputName / "common/history/ai");
	std::ofstream output("output" / outputName / "common/history/ai/99_converter_secret_goals.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/common/history/ai/99_converter_secret_goals.txt");

	output << commonItems::utf8BOM;
	outSecretGoals(output, countries);
	output.close();
}
