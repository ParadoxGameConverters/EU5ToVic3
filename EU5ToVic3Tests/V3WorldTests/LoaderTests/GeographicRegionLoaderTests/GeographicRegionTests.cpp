#include "Loaders/GeographicRegionLoader/GeographicRegion.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_GeographicRegionTests, primitivesDefaultToBlank)
{
	const V3::GeographicRegion region;

	EXPECT_TRUE(region.getName().empty());
	EXPECT_TRUE(region.getShortKey().empty());
	EXPECT_TRUE(region.getStrategicRegions().empty());
	EXPECT_TRUE(region.getStateRegions().empty());
	EXPECT_TRUE(region.getStates().empty());
}

TEST(V3World_GeographicRegionTests, regionCanBeLoaded)
{
	std::stringstream input;
	input << "short_key = \"europe\"\n";
	input << "strategic_regions = { sr:region_western_europe sr:region_balkans }\n";
	input << "state_regions = { STATE_ICELAND STATE_GREENLAND }\n";
	const V3::GeographicRegion region(input, "geographic_region_europe");

	EXPECT_EQ("geographic_region_europe", region.getName());
	EXPECT_EQ("europe", region.getShortKey());
	EXPECT_THAT(region.getStrategicRegions(), testing::UnorderedElementsAre("region_western_europe", "region_balkans"));
	EXPECT_THAT(region.getStateRegions(), testing::UnorderedElementsAre("STATE_ICELAND", "STATE_GREENLAND"));
	EXPECT_TRUE(region.getStates().empty()); // those come from ClayManager.
}

TEST(V3World_GeographicRegionTests, strategicRegionsWithoutPrefixAreAccepted)
{
	std::stringstream input;
	input << "strategic_regions = { sr:region_a region_b }\n";
	const V3::GeographicRegion region(input, "geographic_region_test");

	EXPECT_THAT(region.getStrategicRegions(), testing::UnorderedElementsAre("region_a", "region_b"));
}

TEST(V3World_GeographicRegionTests, unknownKeysAreIgnored)
{
	std::stringstream input;
	input << "short_key = \"test\"\n";
	input << "map_color = { 1 0 0 }\n"; // not a thing in geographic regions.
	input << "state_regions = { STATE_TEST_1 }\n";
	const V3::GeographicRegion region(input, "geographic_region_test");

	EXPECT_EQ("test", region.getShortKey());
	EXPECT_THAT(region.getStateRegions(), testing::UnorderedElementsAre("STATE_TEST_1"));
}
