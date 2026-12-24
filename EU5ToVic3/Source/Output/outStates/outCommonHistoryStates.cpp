#include "outCommonHistoryStates.h"
#include "ClayManager/State/SubState.h"
#include "ModFile.h"
#include <algorithm>
#include <ranges>

namespace
{
void outSubState(std::ostream& output, const V3::SubState& substate)
{
	if (!substate.getOwnerTag())
		return; // Can't craft a state without an owner.
	if (substate.getProvinces().empty())
		return; // Nor without land.

	output << "\t\tcreate_state = {\n";
	output << "\t\t\tcountry = c:" << *substate.getOwnerTag() << "\n";
	output << "\t\t\towned_provinces = { ";
	for (const auto& provinceID: substate.getProvinces() | std::views::keys)
		output << provinceID << " ";
	output << "}\n";
	for (const auto& stateType: substate.getSubStateTypes())
		output << "\t\t\tstate_type = " << stateType << "\n";

	output << "\t\t}\n";
}

void outState(std::ostream& output, const V3::State& state)
{
	output << "\ts:" << state.getName() << " = {\n";
	// Smallest first, as vanilla does. Every create_state fires on_state_created, whose naming scripts look up the state of
	// small places like islands (p:x902089.state for Fernando Po), and those must already have one.
	auto substates = state.getSubStates();
	std::ranges::stable_sort(substates, {}, [](const auto& substate) {
		return substate->getProvinces().size();
	});
	for (const auto& substate: substates)
		outSubState(output, *substate);
	for (const auto& homeLand: state.getHomelands())
		output << "\t\tadd_homeland = cu:" << homeLand << "\n";
	for (const auto& tag: state.getClaims())
		output << "\t\tadd_claim = c:" << tag << "\n";

	output << "\t}\n";
}
} // namespace

void OUT::outCommonHistoryStates(std::ostream& output, const std::map<std::string, std::shared_ptr<V3::State>>& states)
{
	output << "STATES = {\n";
	for (const auto& state: states | std::views::values)
		if (!state->getSubStates().empty()) // states without substates aren't politically interesting.
			outState(output, *state);
	output << "}\n";
}

void OUT::exportCommonHistoryStates(const std::filesystem::path& outputName, const std::map<std::string, std::shared_ptr<V3::State>>& states)
{
	auto output = helpers::createScriptFile(outputName, "common/history/states/99_converter_states.txt");

	outCommonHistoryStates(output, states);
	output.close();
}
