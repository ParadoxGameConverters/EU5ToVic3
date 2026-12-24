#include "PopulationSetupMapper/PopulationSetupMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_PopulationSetupMapperTests, LiteracyLevelsCanBeDetermined)
{
	mappers::PopulationSetupMapper mapper;
	std::stringstream input;
	input << "link = { effect = level1 literacy = 0.0 }\n";
	input << "link = { effect = level2 literacy = 0.1 }\n";
	input << "link = { effect = level3 literacy = 0.2 }\n";
	input << "link = { effect = level4 literacy = 0.5 }\n";
	input << "link = { effect = level5 literacy = 0.7 }\n";
	mapper.loadMappingRules(input);

	EXPECT_EQ("level1", mapper.getLiteracyEffectForLiteracy(0));
	EXPECT_EQ("level2", mapper.getLiteracyEffectForLiteracy(0.1));
	EXPECT_EQ("level3", mapper.getLiteracyEffectForLiteracy(0.25));
	EXPECT_EQ("level4", mapper.getLiteracyEffectForLiteracy(0.5));
	EXPECT_EQ("level5", mapper.getLiteracyEffectForLiteracy(0.79));
}

TEST(Mappers_PopulationSetupMapperTests, WealthLevelsCanBeDetermined)
{
	mappers::PopulationSetupMapper mapper;
	std::stringstream input;
	input << "link = { effect = level1 relative_dev = 0 }\n";
	input << "link = { effect = level2 relative_dev = 0.5 }\n";
	input << "link = { effect = level3 relative_dev = 1 }\n";
	input << "link = { effect = level4 relative_dev = 1.5 }\n";
	mapper.loadMappingRules(input);

	EXPECT_EQ("level1", mapper.getWealthEffectForDevelopment(0));
	EXPECT_EQ("level1", mapper.getWealthEffectForDevelopment(0.4));
	EXPECT_EQ("level3", mapper.getWealthEffectForDevelopment(1));
	EXPECT_EQ("level4", mapper.getWealthEffectForDevelopment(20));
}

TEST(Mappers_PopulationSetupMapperTests, NothingIsPickedBelowTheLowestLevel)
{
	mappers::PopulationSetupMapper mapper;
	std::stringstream input("link = { effect = level1 literacy = 0.2 relative_dev = 0.5 }");
	mapper.loadMappingRules(input);

	EXPECT_TRUE(mapper.getLiteracyEffectForLiteracy(0.1).empty());
	EXPECT_TRUE(mapper.getWealthEffectForDevelopment(0.4).empty());
}

TEST(Mappers_PopulationSetupMapperTests, UnknownKeysAreReportedAndSkipped)
{
	mappers::PopulationSetupMapper mapper;
	std::stringstream input("lnk = { effect = level1 literacy = 0 } link = { effect = level2 literacy = 0 averagedev = 25 }");

	const std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	mapper.loadMappingRules(input);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("Population setup: lnk is not something we know"));
	EXPECT_THAT(log.str(), testing::HasSubstr("Population setup: a link has averagedev, which we don't know"));
	EXPECT_EQ("level2", mapper.getLiteracyEffectForLiteracy(0));
}
