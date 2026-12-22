#include "CountryTierMapper/CountryTierMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CountryTierMappingTests, NoMatchReturnNull)
{
	const mappers::CountryTierMapping mapping;

	EXPECT_FALSE(mapping.matchTier("rank_county", 1));
	EXPECT_FALSE(mapping.matchTier("", 1)); // a blank mapping must not match a blank rank.
}

TEST(Mappers_CountryTierMappingTests, MatchSucceedsOnRank)
{
	std::stringstream input;
	input << "rank = rank_kingdom";
	const mappers::CountryTierMapping mapping(input, "theRank");

	EXPECT_FALSE(mapping.matchTier("rank_empire", 0));
	EXPECT_FALSE(mapping.matchTier("rank_duchy", 0)); // ranks are names now, not a ladder.

	ASSERT_TRUE(mapping.matchTier("rank_kingdom", 0));
	EXPECT_EQ("theRank", *mapping.matchTier("rank_kingdom", 99));
}

TEST(Mappers_CountryTierMappingTests, MatchSucceedsOnRankAndSize)
{
	std::stringstream input;
	input << "rank = rank_kingdom size = 5";
	const mappers::CountryTierMapping mapping(input, "theRank");

	EXPECT_FALSE(mapping.matchTier("rank_kingdom", 10));

	ASSERT_TRUE(mapping.matchTier("rank_kingdom", 5));
	ASSERT_TRUE(mapping.matchTier("rank_kingdom", 2));
	EXPECT_EQ("theRank", *mapping.matchTier("rank_kingdom", 5));
}

TEST(Mappers_CountryTierMappingTests, ProvinceSizeGoesForAnyRank)
{
	std::stringstream input;
	input << "size_provinces = 1";
	const mappers::CountryTierMapping mapping(input, "city_state");

	EXPECT_EQ("city_state", *mapping.matchTier("rank_empire", 1, 1));
	EXPECT_EQ("city_state", *mapping.matchTier("", 1, 1));
	EXPECT_FALSE(mapping.matchTier("rank_county", 1, 2));
	EXPECT_FALSE(mapping.matchTier("rank_county", 1)); // no land, no provinces to count.
}

TEST(Mappers_CountryTierMappingTests, NegativeSizeIsIgnored)
{
	std::stringstream input;
	input << "rank = rank_county size = -3 garbage = { 1 2 }";
	const mappers::CountryTierMapping mapping(input, "theRank");

	EXPECT_EQ("theRank", *mapping.matchTier("rank_county", 7));
}
