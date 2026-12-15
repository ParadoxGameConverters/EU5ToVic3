#include "AdvanceCategoryMapper/AdvanceCategoryMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_AdvanceCategoryMapperTests, keysGoToTheirCategories)
{
	std::stringstream input;
	input << "military = { unlock_unit discipline }\n";
	input << "production = { unlock_building }\n";
	input << "society = { unlock_law }\n";
	input << "ignore = { icon }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(input);

	EXPECT_EQ("mil", *categoryMapper.getCategory("unlock_unit"));
	EXPECT_EQ("mil", *categoryMapper.getCategory("discipline"));
	EXPECT_EQ("dip", *categoryMapper.getCategory("unlock_building")); // production counts as dip.
	EXPECT_EQ("adm", *categoryMapper.getCategory("unlock_law"));
}

TEST(Mappers_AdvanceCategoryMapperTests, ignoredKeysAreKnownButHaveNoCategory)
{
	std::stringstream input;
	input << "military = { unlock_unit }\n";
	input << "ignore = { icon requires }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(input);

	EXPECT_FALSE(categoryMapper.getCategory("icon"));
	EXPECT_TRUE(categoryMapper.isKnown("icon"));
	EXPECT_TRUE(categoryMapper.isKnown("unlock_unit"));
	EXPECT_FALSE(categoryMapper.getCategory("space_program"));
	EXPECT_FALSE(categoryMapper.isKnown("space_program"));
}

TEST(Mappers_AdvanceCategoryMapperTests, keyListedTwiceKeepsItsFirstCategory)
{
	std::stringstream input;
	input << "military = { global_maritime_presence_modifier }\n";
	input << "production = { global_maritime_presence_modifier }\n";
	input << "garbage = { whatever }\n";
	mappers::AdvanceCategoryMapper categoryMapper;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	categoryMapper.loadMappingRules(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("mil", *categoryMapper.getCategory("global_maritime_presence_modifier"));
	EXPECT_FALSE(categoryMapper.isKnown("whatever"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Advance key global_maritime_presence_modifier is listed as both mil and dip. Keeping mil."));
}
