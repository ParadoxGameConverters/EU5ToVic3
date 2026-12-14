#include "ColonialCleanupMapper/ColonialCleanupMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::UnorderedElementsAre;

TEST(Mappers_ColonialCleanupMapperTests, mapperDefaultsToNoRegions)
{
	std::stringstream input;
	mappers::ColonialCleanupMapper mapper;
	mapper.loadColonialCleanup(input);

	EXPECT_TRUE(mapper.getRegions().empty());
}

TEST(Mappers_ColonialCleanupMapperTests, regionsCanBeLoadedAndGarbageIgnored)
{
	std::stringstream input;
	input << "region = north_america\n";
	input << "region = south_america\n";
	input << "region = north_america\n"; // twice is once.
	input << "continent = oceania\n";
	input << "garbage = { region = europe }\n";
	mappers::ColonialCleanupMapper mapper;
	mapper.loadColonialCleanup(input);

	EXPECT_THAT(mapper.getRegions(), UnorderedElementsAre("north_america", "south_america"));
}
