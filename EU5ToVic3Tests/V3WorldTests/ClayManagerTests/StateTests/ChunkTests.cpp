#include "ClayManager/State/Chunk.h"
#include "ProvinceManager/EU5Location.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
V3::Chunk prepChunk()
{
	// make a few locations
	EU5::Location location2(2, "land_two");
	location2.setOwnerTag("TA2");
	location2.addPop(EU5::Pop("peasants", "culture", "religion", 27)); // weight 27
	location2.addCapital("TA2");													 // we're transfering this as well.
	EU5::Location location3(3, "land_three");
	location3.setOwnerTag("TA3");
	location3.addPop(EU5::Pop("peasants", "culture2", "religion2", 3)); // weight 3
	location3.addCapital("TA3");													  // we're making both capitals to make things dramatic.

	// shove locations into a chunk.
	V3::Chunk chunk;
	chunk.addSourceProvinceData(location2, 27);
	chunk.addSourceProvinceData(location3, 3);

	return chunk;
}
} // namespace

TEST(V3World_ChunkTests, SourceProvinceDataCanBeAdded)
{
	const auto chunk = prepChunk();

	const auto& spdata = chunk.getSourceProvinceData();
	ASSERT_EQ(2, spdata.size());
	const auto& [sp1, sp1weight] = spdata[0];
	const auto& [sp2, sp2weight] = spdata[1];

	EXPECT_EQ("land_two", sp1.name);
	EXPECT_EQ("TA2", sp1.owner);
	EXPECT_DOUBLE_EQ(27, sp1.weight);
	ASSERT_EQ(1, sp1.pops.size());
	EXPECT_EQ("culture", sp1.pops[0].getCulture());
	EXPECT_EQ("religion", sp1.pops[0].getReligion());
	EXPECT_DOUBLE_EQ(27, sp1.pops[0].getSize()); // pops are NOT scaled by link weight.
	EXPECT_THAT(sp1.eu5Capitals, testing::UnorderedElementsAre("TA2"));
	EXPECT_DOUBLE_EQ(27, sp1weight);

	EXPECT_EQ("land_three", sp2.name);
	EXPECT_EQ("TA3", sp2.owner);
	EXPECT_DOUBLE_EQ(3, sp2.weight);
	ASSERT_EQ(1, sp2.pops.size());
	EXPECT_EQ("culture2", sp2.pops[0].getCulture());
	EXPECT_EQ("religion2", sp2.pops[0].getReligion());
	EXPECT_DOUBLE_EQ(3, sp2.pops[0].getSize());
	EXPECT_THAT(sp2.eu5Capitals, testing::UnorderedElementsAre("TA3"));
	EXPECT_DOUBLE_EQ(3, sp2weight);
}

TEST(V3World_ChunkTests, CoresAndBuildingsAreTransferred)
{
	EU5::Location location(1, "land_one");
	location.addCore("TA1");
	location.addCore("TA2");
	location.addBuilding("marketplace");

	V3::Chunk chunk;
	chunk.addSourceProvinceData(location, 1);

	const auto& [data, weight] = chunk.getSourceProvinceData()[0];
	EXPECT_THAT(data.cores, testing::UnorderedElementsAre("TA1", "TA2"));
	EXPECT_THAT(data.buildingLevels, testing::UnorderedElementsAre(testing::Pair("marketplace", 1)));
}

TEST(V3World_ChunkTests, CapitalsCanBeReported)
{
	const auto chunk = prepChunk();

	EXPECT_THAT(chunk.getKnownCapitals(), testing::UnorderedElementsAre("TA2", "TA3"));
}

TEST(V3World_ChunkTests, OwnerWeightsCanBeCalced)
{
	const auto chunk = prepChunk();

	const auto ownerWeights = chunk.calcOwnerWeights();

	EXPECT_THAT(ownerWeights, testing::UnorderedElementsAre(std::pair("TA2", 27), std::pair("TA3", 3)));
}

TEST(V3World_ChunkTests, UnownedLocationsDontWeighIn)
{
	EU5::Location location(1, "wasteland");

	V3::Chunk chunk;
	chunk.addSourceProvinceData(location, 1);

	EXPECT_TRUE(chunk.calcOwnerWeights().empty());
}

TEST(V3World_ChunkTests, TotalSourceProvinceWeightCanBeCalced)
{
	const auto chunk = prepChunk();

	// sum all all weight 27 + 3 = 30, divided by number of sources (2) = 15
	const auto totalWeight = chunk.getTotalSourceProvinceWeight();

	EXPECT_DOUBLE_EQ(15, totalWeight);
}

TEST(V3World_ChunkTests, EmptyChunkHasNoWeight)
{
	const V3::Chunk chunk;

	EXPECT_DOUBLE_EQ(0, chunk.getTotalSourceProvinceWeight());
}

TEST(V3World_ChunkTests, ChunkCanDetectSourceSeaProvinces)
{
	// make a sea location
	auto sea = EU5::Location();
	sea.setSea();

	// shove location into a chunk.
	V3::Chunk chunk;
	chunk.addSourceProvinceData(sea, 1);

	EXPECT_TRUE(chunk.isSea());
}
