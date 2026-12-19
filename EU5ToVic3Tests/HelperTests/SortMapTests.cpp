#include "Helpers/SortMap.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Helpers_SortMapTests, keysComeHighestValueFirst)
{
	const std::map<std::string, int> map = {{"a", 1}, {"b", 3}, {"c", 2}};

	EXPECT_THAT(helpers::sortMap(map), testing::ElementsAre("b", "c", "a"));
}

TEST(Helpers_SortMapTests, lessPutsLowestValueFirst)
{
	const std::map<std::string, double> map = {{"a", 0.5}, {"b", -1.0}, {"c", 2.5}};

	EXPECT_THAT(helpers::sortMap(map, std::ranges::less{}), testing::ElementsAre("b", "a", "c"));
}

TEST(Helpers_SortMapTests, emptyMapGivesNoKeys)
{
	EXPECT_TRUE(helpers::sortMap(std::map<std::string, int>{}).empty());
}
