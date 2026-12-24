#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "PopManager/LandSettler.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<V3::SubState> makeSubState(const std::vector<V3::Pop>& thePops, const bool incorporated = true)
{
	const auto subState = std::make_shared<V3::SubState>(std::make_shared<V3::State>(), V3::ProvinceMap{});
	V3::SubStatePops pops;
	pops.setPops(thePops);
	subState->setSubStatePops(pops);
	subState->setIncorporated(incorporated);
	return subState;
}
int count(const std::shared_ptr<V3::SubState>& subState)
{
	return subState->getSubStatePops().getPopCount();
}
} // namespace

TEST(V3World_LandSettlerTests, SurplusSpreadsByFreeLand)
{
	const auto crowded = makeSubState({V3::Pop("swedish", "catholic", "", 100000)});
	const auto roomy = makeSubState({V3::Pop("swedish", "catholic", "", 10000)});
	const auto lessRoomy = makeSubState({});

	const auto settlement = V3::LandSettler::settle({{crowded, 40000}, {roomy, 70000}, {lessRoomy, 30000}});

	EXPECT_DOUBLE_EQ(60000, settlement.moved);
	EXPECT_DOUBLE_EQ(0, settlement.landless);
	EXPECT_EQ(40000, count(crowded));
	EXPECT_EQ(50000, count(roomy)); // two thirds of the room, two thirds of the people.
	EXPECT_EQ(20000, count(lessRoomy));
	EXPECT_EQ(1, roomy->getSubStatePops().getPops().size()); // they join their own kind.
}

TEST(V3World_LandSettlerTests, PeopleKeepWhoTheyAre)
{
	const auto crowded = makeSubState({V3::Pop("swedish", "catholic", "", 30000), V3::Pop("finnish", "orthodox", "", 10000)});
	const auto roomy = makeSubState({V3::Pop("danish", "catholic", "", 1000)});

	V3::LandSettler::settle({{crowded, 20000}, {roomy, 100000}});

	const auto& pops = roomy->getSubStatePops().getPops();
	ASSERT_EQ(3, pops.size());
	EXPECT_EQ(1000, pops[0].getSize());
	EXPECT_EQ("finnish", pops[1].getCulture());
	EXPECT_EQ("orthodox", pops[1].getReligion());
	EXPECT_EQ(5000, pops[1].getSize());
	EXPECT_EQ("swedish", pops[2].getCulture());
	EXPECT_EQ(15000, pops[2].getSize());
}

TEST(V3World_LandSettlerTests, FullCountriesKeepTheirLandless)
{
	const auto crowded = makeSubState({V3::Pop("javan", "sunni", "", 100000)});
	const auto alsoCrowded = makeSubState({V3::Pop("javan", "sunni", "", 60000)});
	const auto roomy = makeSubState({});

	const auto settlement = V3::LandSettler::settle({{crowded, 20000}, {alsoCrowded, 40000}, {roomy, 50000}});

	EXPECT_DOUBLE_EQ(50000, settlement.moved);
	EXPECT_DOUBLE_EQ(50000, settlement.landless);
	EXPECT_EQ(60000, count(crowded)); // half of each surplus finds a place.
	EXPECT_EQ(50000, count(alsoCrowded));
	EXPECT_EQ(50000, count(roomy));
}

TEST(V3World_LandSettlerTests, UnincorporatedLandComesLast)
{
	const auto crowded = makeSubState({V3::Pop("swedish", "catholic", "", 100000)});
	const auto home = makeSubState({});
	const auto colony = makeSubState({}, false);

	V3::LandSettler::settle({{crowded, 40000}, {colony, 500000}, {home, 50000}});

	EXPECT_EQ(50000, count(home));
	EXPECT_EQ(10000, count(colony));
}

TEST(V3World_LandSettlerTests, SlavesStay)
{
	const auto crowded = makeSubState({V3::Pop("swedish", "catholic", "", 10000), V3::Pop("bantu", "animist", "slaves", 90000)});
	const auto roomy = makeSubState({});

	const auto settlement = V3::LandSettler::settle({{crowded, 20000}, {roomy, 500000}});

	EXPECT_DOUBLE_EQ(10000, settlement.moved);
	EXPECT_DOUBLE_EQ(70000, settlement.landless);
	EXPECT_EQ(90000, crowded->getSubStatePops().getSlavePopCount());
}

TEST(V3World_LandSettlerTests, CountingMovesNobody)
{
	const auto crowded = makeSubState({V3::Pop("swedish", "catholic", "", 100000)});
	const auto roomy = makeSubState({});

	EXPECT_DOUBLE_EQ(60000, V3::LandSettler::countLandless({{crowded, 40000}, {roomy, 500000}}));
	EXPECT_EQ(0, count(roomy));
}
