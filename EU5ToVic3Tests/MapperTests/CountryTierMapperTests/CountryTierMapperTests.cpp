#include "CountryTierMapper/CountryTierMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_CountryTierMapperTests, RanksCanBeMatchedFromFile)
{
	mappers::CountryTierMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_tiers.txt");

	EXPECT_EQ("city_state", mapper.matchCountryTier("rank_kingdom", 1, 1)); // one province is a city state, whatever the rank.
	EXPECT_EQ("principality", mapper.matchCountryTier("rank_county", 1, 2));
	EXPECT_EQ("grand_principality", mapper.matchCountryTier("rank_kingdom", 3));
	EXPECT_EQ("kingdom", mapper.matchCountryTier("rank_kingdom", 4));
}

TEST(Mappers_CountryTierMapperTests, FirstMatchWins)
{
	std::stringstream input;
	input << "city_state = { rank = rank_county }\n";
	input << "principality = { rank = rank_county }\n"; // never reached
	mappers::CountryTierMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("city_state", mapper.matchCountryTier("rank_county", 50));
}

TEST(Mappers_CountryTierMapperTests, UnknownAndMissingRanksGiveNothing)
{
	mappers::CountryTierMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_tiers.txt");

	EXPECT_FALSE(mapper.matchCountryTier("rank_empire", 4)); // not in the test file
	EXPECT_FALSE(mapper.matchCountryTier("", 4, 7));			// 990 EU5 countries carry no rank at all
	EXPECT_FALSE(mapper.matchCountryTier("rank_of_nonsense", 0));
}
