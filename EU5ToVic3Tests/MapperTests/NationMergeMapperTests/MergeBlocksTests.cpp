#include "NationMergeMapper/MergeBlock.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::ElementsAre;
using testing::UnorderedElementsAre;

TEST(Mappers_MergeBlockTests, primitivesDefaultToDefaults)
{
	std::stringstream input;
	const mappers::MergeBlock block(input);

	EXPECT_TRUE(block.getMasters().empty());
	EXPECT_TRUE(block.getSlaves().empty());
	EXPECT_TRUE(block.getRegions().empty());
	EXPECT_FALSE(block.shouldMerge());
}

TEST(Mappers_MergeBlockTests, mergeBlockCanBeLoaded)
{
	std::stringstream input;
	input << "master = FRA\n";
	input << "slave = ALE\n";
	input << "slave = ALS\n";
	input << "region = france_region\n";
	input << "region = paris_province\n";
	input << "merge = yes\n";

	const mappers::MergeBlock block(input);
	EXPECT_THAT(block.getMasters(), ElementsAre("FRA"));
	EXPECT_THAT(block.getSlaves(), UnorderedElementsAre("ALE", "ALS"));
	EXPECT_THAT(block.getRegions(), UnorderedElementsAre("france_region", "paris_province"));
	EXPECT_TRUE(block.shouldMerge());
}

TEST(Mappers_MergeBlockTests, mastersKeepTheirOrder)
{
	// The first master alive takes the block, so the order they're written in is the order of succession.
	std::stringstream input;
	input << "master = UBV\n";
	input << "master = BAV\n";
	input << "master = LBV\n";

	const mappers::MergeBlock block(input);
	EXPECT_THAT(block.getMasters(), ElementsAre("UBV", "BAV", "LBV"));
}

TEST(Mappers_MergeBlockTests, anythingButYesDoesNotMerge)
{
	std::stringstream input;
	input << "master = FRA\n";
	input << "merge = maybe\n";

	const mappers::MergeBlock block(input);
	EXPECT_FALSE(block.shouldMerge());
}
