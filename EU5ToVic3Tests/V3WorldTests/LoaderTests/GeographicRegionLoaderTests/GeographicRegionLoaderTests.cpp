#include "Loaders/GeographicRegionLoader/GeographicRegion.h"
#include "Loaders/GeographicRegionLoader/GeographicRegionLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});
}

TEST(V3World_GeographicRegionLoaderTests, geographicRegionsDefaultToEmpty)
{
	const V3::GeographicRegionLoader loader;

	EXPECT_TRUE(loader.getGeographicRegions().empty());
}

TEST(V3World_GeographicRegionLoaderTests, geographicRegionsCanBeLoadedFromDisk)
{
	V3::GeographicRegionLoader loader;
	loader.loadGeographicRegions(modFS);

	// 6 sane-ish ones in 01_test_geographic_regions.txt (junk is dropped, empty is kept), 3 in 06_test_old_strategic_regions.txt.
	EXPECT_EQ(9, loader.getGeographicRegions().size());

	const auto& continent = loader.getGeographicRegions().at("geographic_region_test_continent");
	EXPECT_EQ("test_continent", continent->getShortKey());
	EXPECT_THAT(continent->getStrategicRegions(), testing::UnorderedElementsAre("region_a", "region_b"));
	EXPECT_TRUE(continent->getStateRegions().empty());

	const auto& inner = loader.getGeographicRegions().at("geographic_region_inner_old");
	EXPECT_EQ("inner_old", inner->getShortKey());
	EXPECT_TRUE(inner->getStrategicRegions().empty());
	EXPECT_THAT(inner->getStateRegions(), testing::UnorderedElementsAre("STATE_TEST_1", "STATE_TEST_2"));
}

TEST(V3World_GeographicRegionLoaderTests, nonTXTfilesAreIgnored)
{
	V3::GeographicRegionLoader loader;
	loader.loadGeographicRegions(modFS);

	EXPECT_FALSE(loader.getGeographicRegions().contains("geographic_region_ignored"));
}

TEST(V3World_GeographicRegionLoaderTests, junkRegionsAreSkippedWithWarning)
{
	std::stringstream input;
	input << "geographic_region_junk = 123\n";
	input << "geographic_region_after_junk = { short_key = \"after\" state_regions = { STATE_TEST_1 } }\n";

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	V3::GeographicRegionLoader loader;
	loader.loadGeographicRegions(input);

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Geographic region geographic_region_junk is not a block (= 123). Ignoring.)"));
	EXPECT_FALSE(loader.getGeographicRegions().contains("geographic_region_junk"));
	ASSERT_TRUE(loader.getGeographicRegions().contains("geographic_region_after_junk")); // and the junk didn't swallow its neighbor.
	EXPECT_EQ("after", loader.getGeographicRegions().at("geographic_region_after_junk")->getShortKey());
}

TEST(V3World_GeographicRegionLoaderTests, emptyRegionsAreKeptWithWarning)
{
	std::stringstream input;
	input << "geographic_region_empty = { short_key = \"empty\" }\n";

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	V3::GeographicRegionLoader loader;
	loader.loadGeographicRegions(input);

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(),
		 testing::HasSubstr(R"([WARNING] Geographic region geographic_region_empty lists neither strategic regions nor states. It will match nothing.)"));
	EXPECT_TRUE(loader.getGeographicRegions().contains("geographic_region_empty"));
}

TEST(V3World_GeographicRegionLoaderTests, redefinedRegionsOverrideWithWarning)
{
	std::stringstream input;
	input << "geographic_region_twice = { short_key = \"first\" state_regions = { STATE_TEST_1 } }\n";
	input << "geographic_region_twice = { short_key = \"second\" state_regions = { STATE_TEST_2 } }\n";

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	V3::GeographicRegionLoader loader;
	loader.loadGeographicRegions(input);

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Geographic region geographic_region_twice is defined twice. The later definition wins.)"));
	EXPECT_EQ("second", loader.getGeographicRegions().at("geographic_region_twice")->getShortKey());
}
