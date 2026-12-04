#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "Output/outPops/outPops.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<V3::SubState> makeSubState(const std::shared_ptr<V3::State>& state, const std::string& ownerTag, const std::vector<V3::Pop>& pops)
{
	auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{{"x000001", std::make_shared<V3::Province>()}});
	if (!ownerTag.empty())
	{
		const auto owner = std::make_shared<V3::Country>();
		owner->setTag(ownerTag);
		subState->setOwner(owner);
	}
	subState->addPops(pops);
	state->addSubState(subState);
	return subState;
}
} // namespace

TEST(Output_OutPopsTests, PopsAreWrittenPerSubState)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_SVEALAND");
	makeSubState(state, "SWE", {V3::Pop("swedish", "protestant", "", 1000), V3::Pop("finnish", "", "slaves", 5)});

	std::stringstream output;
	OUT::outPops(output, {{"STATE_SVEALAND", state}});

	std::stringstream expected;
	expected << "POPS = {\n";
	expected << "\ts:STATE_SVEALAND = {\n";
	expected << "\t\tregion_state:SWE = {\n";
	expected << "\t\t\tcreate_pop = {\n";
	expected << "\t\t\t\tculture = swedish\n";
	expected << "\t\t\t\treligion = protestant\n";
	expected << "\t\t\t\tsize = 1000\n";
	expected << "\t\t\t}\n";
	expected << "\t\t\tcreate_pop = {\n";
	expected << "\t\t\t\tculture = finnish\n"; // no religion: the game picks the culture's own.
	expected << "\t\t\t\tpop_type = slaves\n";
	expected << "\t\t\t\tsize = 5\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutPopsTests, EmptyPopsOwnerlessSubStatesAndEmptyStatesAreSkipped)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_SVEALAND");
	makeSubState(state, "SWE", {V3::Pop("swedish", "protestant", "", 0), V3::Pop("swedish", "catholic", "", 10)});
	makeSubState(state, "", {V3::Pop("swedish", "protestant", "", 1000)}); // nobody would hold these.
	const auto emptyState = std::make_shared<V3::State>();
	emptyState->setStateName("STATE_EMPTY");

	std::stringstream output;
	OUT::outPops(output, {{"STATE_SVEALAND", state}, {"STATE_EMPTY", emptyState}});

	EXPECT_THAT(output.str(), testing::HasSubstr("religion = catholic"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("religion = protestant")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("STATE_EMPTY")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("size = 0")));
}
