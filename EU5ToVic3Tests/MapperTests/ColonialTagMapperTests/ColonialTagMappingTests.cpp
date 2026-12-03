#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "ColonialRegionMapper/ColonialRegionMapper.h"
#include "ColonialTagMapper/ColonialTagMapping.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_ColonialTagMappingTests, MatchFailsForNoSubStates)
{

	std::stringstream input;
	input << "region = STATE_BRITISH_COLUMBIA tag = COL";
	const mappers::ColonialTagMapping mapping(input);

	const auto country = std::make_shared<V3::Country>();

	const auto& match = mapping.matchColonialTag(*country, {}, {});

	EXPECT_FALSE(match);
}

TEST(Mappers_ColonialTagMappingTests, MatchFailsForNoCapital)
{

	std::stringstream input;
	input << "region = STATE_BRITISH_COLUMBIA tag = COL";
	const mappers::ColonialTagMapping mapping(input);

	const auto country = std::make_shared<V3::Country>();
	const auto subState = std::make_shared<V3::SubState>();
	country->addSubState(subState);

	const auto& match = mapping.matchColonialTag(*country, {}, {});

	EXPECT_FALSE(match);
}

TEST(Mappers_ColonialTagMappingTests, MatchPassesForCorrectCapital)
{

	std::stringstream input;
	input << "region = STATE_BRITISH_COLUMBIA tag = COL";
	const mappers::ColonialTagMapping mapping(input);

	const auto country = std::make_shared<V3::Country>();
	const auto subState = std::make_shared<V3::SubState>();
	country->addSubState(subState);
	V3::ProcessedData data;
	data.capitalStateName = "STATE_BRITISH_COLUMBIA";
	country->setProcessedData(data);

	const auto& match = mapping.matchColonialTag(*country, {}, {});

	ASSERT_TRUE(match);
	EXPECT_EQ("COL", *match);
}

namespace
{
std::shared_ptr<V3::SubState> subStateIn(const std::string& stateName)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName(stateName);
	const auto subState = std::make_shared<V3::SubState>();
	subState->setHomeState(state);
	return subState;
}
} // namespace

TEST(Mappers_ColonialTagMappingTests, LandMatchPassesWhenMostOfTheLandIsThere)
{
	std::stringstream input;
	input << "region = STATE_BRITISH_COLUMBIA tag = COL";
	const mappers::ColonialTagMapping mapping(input);

	// Capital in Alaska, but two of three states in British Columbia.
	const auto country = std::make_shared<V3::Country>();
	country->addSubState(subStateIn("STATE_ALASKA"));
	country->addSubState(subStateIn("STATE_BRITISH_COLUMBIA"));
	country->addSubState(subStateIn("STATE_BRITISH_COLUMBIA"));
	V3::ProcessedData data;
	data.capitalStateName = "STATE_ALASKA";
	country->setProcessedData(data);

	EXPECT_FALSE(mapping.matchColonialTag(*country, {}, {}));
	const auto& match = mapping.matchColonialTagByLand(*country, {});
	ASSERT_TRUE(match);
	EXPECT_EQ("COL", *match);
}

TEST(Mappers_ColonialTagMappingTests, LandMatchFailsForHalfTheLand)
{
	std::stringstream input;
	input << "region = STATE_BRITISH_COLUMBIA tag = COL";
	const mappers::ColonialTagMapping mapping(input);

	const auto country = std::make_shared<V3::Country>();
	country->addSubState(subStateIn("STATE_ALASKA"));
	country->addSubState(subStateIn("STATE_BRITISH_COLUMBIA"));

	EXPECT_FALSE(mapping.matchColonialTagByLand(*country, {}));
}
