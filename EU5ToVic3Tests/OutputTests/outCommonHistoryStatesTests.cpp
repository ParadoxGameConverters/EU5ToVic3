#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "Output/outStates/outCommonHistoryStates.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<V3::SubState> makeSubState(const std::shared_ptr<V3::State>& state, const std::string& ownerTag, const std::vector<std::string>& provinces)
{
	V3::ProvinceMap provinceMap;
	for (const auto& province: provinces)
		provinceMap.emplace(province, std::make_shared<V3::Province>());
	auto subState = std::make_shared<V3::SubState>(state, provinceMap);
	if (!ownerTag.empty())
	{
		const auto owner = std::make_shared<V3::Country>();
		owner->setTag(ownerTag);
		subState->setOwner(owner);
	}
	state->addSubState(subState);
	return subState;
}
} // namespace

TEST(Output_OutCommonHistoryStatesTests, StatesAreWrittenWithSubStatesAndHomelands)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_SVEALAND");
	makeSubState(state, "SWE", {"x000001", "x000002"})->setSubStateTypes({"unincorporated"});
	makeSubState(state, "DAN", {"x000003"});
	state->addHomeland("swedish");

	std::stringstream output;
	OUT::outCommonHistoryStates(output, {{"STATE_SVEALAND", state}});

	std::stringstream expected;
	expected << "STATES = {\n";
	expected << "\ts:STATE_SVEALAND = {\n";
	// Smallest substate first, as vanilla does.
	expected << "\t\tcreate_state = {\n";
	expected << "\t\t\tcountry = c:DAN\n";
	expected << "\t\t\towned_provinces = { x000003 }\n";
	expected << "\t\t}\n";
	expected << "\t\tcreate_state = {\n";
	expected << "\t\t\tcountry = c:SWE\n";
	expected << "\t\t\towned_provinces = { x000001 x000002 }\n";
	expected << "\t\t\tstate_type = unincorporated\n";
	expected << "\t\t}\n";
	expected << "\t\tadd_homeland = cu:swedish\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCommonHistoryStatesTests, OwnerlessAndLandlessSubStatesAndEmptyStatesAreSkipped)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_SVEALAND");
	makeSubState(state, "", {"x000001"}); // nobody's
	makeSubState(state, "SWE", {});		  // nowhere
	const auto emptyState = std::make_shared<V3::State>();
	emptyState->setStateName("STATE_EMPTY");

	std::stringstream output;
	OUT::outCommonHistoryStates(output, {{"STATE_SVEALAND", state}, {"STATE_EMPTY", emptyState}});

	EXPECT_EQ("STATES = {\n\ts:STATE_SVEALAND = {\n\t}\n}\n", output.str());
}
