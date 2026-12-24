#include "NationMergeMapper/NationMergeMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_NationMergeMapperTests, primitivesDefaultToDefaults)
{
	std::stringstream input;
	mappers::NationMergeMapper mapper;
	mapper.loadNationMerge(input);

	EXPECT_FALSE(mapper.getMergeShogunate());
	EXPECT_TRUE(mapper.getShogunateMaster().empty());
	EXPECT_TRUE(mapper.getMergeBlocks().empty());
}

TEST(Mappers_NationMergeMapperTests, shogunateMergeCanBeSet)
{
	std::stringstream input;
	input << "merge_shogunate = yes\n";
	input << "shogunate_master = JAP\n";
	mappers::NationMergeMapper mapper;
	mapper.loadNationMerge(input);

	EXPECT_TRUE(mapper.getMergeShogunate());
	EXPECT_EQ("JAP", mapper.getShogunateMaster());
	EXPECT_TRUE(mapper.getMergeBlocks().empty()); // neither of the two is a block.
}

TEST(Mappers_NationMergeMapperTests, mergeBlocksCanBeLoaded)
{
	std::stringstream input;
	input << "france = {\n";
	input << "	master = FRA\n";
	input << "	slave = ALE\n";
	input << "	slave = ALS\n";
	input << "	region = france_region\n";
	input << "	merge = yes\n";
	input << "}\n";
	input << "ireland = {\n";
	input << "	master = IRE\n";
	input << "	slave = ULS\n";
	input << "	slave = TYR\n";
	input << "	merge = no\n";
	input << "}\n";
	mappers::NationMergeMapper mapper;
	mapper.loadNationMerge(input);

	ASSERT_EQ(2, mapper.getMergeBlocks().size());
	const auto& france = mapper.getMergeBlocks()[0];
	const auto& ireland = mapper.getMergeBlocks()[1];

	EXPECT_THAT(france.getMasters(), testing::ElementsAre("FRA"));
	EXPECT_THAT(france.getSlaves(), testing::UnorderedElementsAre("ALE", "ALS"));
	EXPECT_THAT(france.getRegions(), testing::UnorderedElementsAre("france_region"));
	EXPECT_TRUE(france.shouldMerge());

	EXPECT_THAT(ireland.getMasters(), testing::ElementsAre("IRE"));
	EXPECT_THAT(ireland.getSlaves(), testing::UnorderedElementsAre("ULS", "TYR"));
	EXPECT_TRUE(ireland.getRegions().empty());
	EXPECT_FALSE(ireland.shouldMerge());
}

TEST(Mappers_NationMergeMapperTests, misspelledKeysAreReportedAndSkipped)
{
	std::stringstream input;
	input << "merge_shogunat = yes\n";
	input << "shogunate_master = JAP\n";
	input << "france = { merge = yes master = FRA regoin = france_region slave = ALE }\n";
	mappers::NationMergeMapper mapper;

	const std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	mapper.loadNationMerge(input);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("merge_shogunat is neither a block nor a setting we know"));
	EXPECT_THAT(log.str(), testing::HasSubstr("a block has regoin, which we don't know"));
	EXPECT_FALSE(mapper.getMergeShogunate());
	EXPECT_EQ("JAP", mapper.getShogunateMaster());
	ASSERT_EQ(1, mapper.getMergeBlocks().size());
	EXPECT_TRUE(mapper.getMergeBlocks()[0].getRegions().empty());
	EXPECT_THAT(mapper.getMergeBlocks()[0].getSlaves(), testing::UnorderedElementsAre("ALE"));
}
