#include "outStrategies.h"
#include "ModFile.h"
#include <ranges>

namespace
{
void outCountryStrategies(std::ostream& output, const std::map<std::string, int>& strategies)
{
	if (strategies.empty())
		return;
	if (strategies.size() == 1)
	{
		output << "\t\tset_strategy = " << strategies.begin()->first << "\n";
	}
	else
	{
		output << "\t\trandom_list = {\n";

		for (const auto& [strategy, value]: strategies)
			output << "\t\t\t" << value << " = { set_strategy = " << strategy << " }\n";

		output << "\t\t}\n";
	}
}
} // namespace

void OUT::outStrategies(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	output << "AI = {\n";
	for (const auto& country: countries | std::views::values)
	{
		if (country->getProcessedData().admStrategies.empty() && country->getProcessedData().dipStrategies.empty() &&
			 country->getProcessedData().polStrategies.empty())
			continue;

		// ?= - landed today doesn't mean alive at game start.
		output << "\tc:" << country->getTag() << " ?= {\n";
		outCountryStrategies(output, country->getProcessedData().admStrategies);
		outCountryStrategies(output, country->getProcessedData().dipStrategies);
		outCountryStrategies(output, country->getProcessedData().polStrategies);
		output << "\t}\n";
	}
	output << "}\n";
}

void OUT::exportStrategies(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	auto output = helpers::createScriptFile(outputName, "common/history/ai/99_converter_strategy.txt");

	outStrategies(output, countries);
	output.close();
}
