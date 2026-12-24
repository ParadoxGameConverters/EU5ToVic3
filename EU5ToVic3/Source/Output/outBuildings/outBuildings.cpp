#include "outBuildings.h"
#include "ClayManager/State/SubState.h"
#include "ModFile.h"
#include "PoliticalManager/Country/Country.h"
#include <algorithm>
#include <ranges>

namespace
{
void outPMs(std::ostream& output, const V3::Building& building)
{
	output << "\t\t\t\tactivate_production_methods = {";
	for (const auto& PM: building.getPMs())
	{
		output << " \"" << PM << "\"";
	}
	output << " }\n";
}
void outShareholders(std::ostream& output, const V3::Building& building)
{
	for (const auto& shareholder: building.getShareholders())
	{
		output << "\t\t\t\tadd_ownership = {\n";
		if (shareholder.type == "national" || shareholder.type == "national_service")
		{
			output << "\t\t\t\t\tcountry = {\n";
			output << "\t\t\t\t\t\tcountry = c:" << shareholder.tag << "\n";
			output << "\t\t\t\t\t\tlevels = " << shareholder.level << "\n";
		}
		else
		{
			// Local owners are the building's own workers. The rest own it from another building: a manor house, a financial district.
			output << "\t\t\t\t\tbuilding = {\n";
			output << "\t\t\t\t\t\ttype = " << (shareholder.type == "local" ? building.getName() : shareholder.type) << "\n";
			output << "\t\t\t\t\t\tcountry = c:" << shareholder.tag << "\n";
			output << "\t\t\t\t\t\tlevels = " << shareholder.level << "\n";
			output << "\t\t\t\t\t\tregion = " << shareholder.state << "\n";
		}
		output << "\t\t\t\t\t}\n";
		output << "\t\t\t\t}\n";
	}
}

void outBuilding(std::ostream& output, const V3::Building& building)
{
	output << "\t\t\tcreate_building = {\n";
	output << "\t\t\t\tbuilding = \"" << building.getName() << "\"\n";

	outShareholders(output, building);

	output << "\t\t\t\treserves = " << 1 << "\n";

	outPMs(output, building);

	output << "\t\t\t}\n";
}
void outSubStateBuildings(std::ostream& output, const V3::SubState& subState)
{
	if (!subState.getOwner())
		return;
	output << "\t\tregion_state:" << subState.getOwner()->getTag() << " = {\n";
	for (const auto& building: subState.getBuildings())
		outBuilding(output, *building);
	for (const auto& element: subState.getVanillaBuildingElements())
		output << "\t\t\t" << element << "\n";
	output << "\t\t}\n";
}
void outStateBuildings(std::ostream& output, const V3::State& state)
{
	output << "\ts:" << state.getName() << " = {\n";
	for (const auto& substate: state.getSubStates())
	{
		if (substate->getBuildings().empty() && substate->getVanillaBuildingElements().empty())
			continue;
		outSubStateBuildings(output, *substate);
	}
	output << "\t}\n";
}
} // namespace

void OUT::outBuildings(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::State>>& states)
{
	output << "BUILDINGS = {\n";
	for (const auto& state: states | std::views::values)
	{
		const auto& subs = state->getSubStates();
		if (std::ranges::all_of(subs, [](const auto& subState) {
				 return subState->getBuildings().empty() && subState->getVanillaBuildingElements().empty();
			 }))
		{
			continue;
		}

		outStateBuildings(output, *state);
	}
	output << "}\n";
}

void OUT::exportBuildings(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::State>>& states)
{
	auto output = helpers::createScriptFile(outputName, "common/history/buildings/99_converted_buildings.txt");

	outBuildings(output, states);
	output.close();
}
