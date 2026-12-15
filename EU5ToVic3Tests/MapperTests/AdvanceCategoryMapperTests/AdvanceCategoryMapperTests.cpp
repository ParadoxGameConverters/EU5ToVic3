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

TEST(Mappers_AdvanceCategoryMapperTests, alternativesShareTheirFirstKey)
{
	std::stringstream input;
	input << "society = { monthly_legitimacy monthly_republican_tradition monthly_devotion unlock_law }\n";
	input << "alternatives = { monthly_legitimacy monthly_republican_tradition monthly_devotion }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(input);

	EXPECT_EQ("monthly_legitimacy", *categoryMapper.getAlternatives("monthly_legitimacy"));
	EXPECT_EQ("monthly_legitimacy", *categoryMapper.getAlternatives("monthly_devotion"));
	EXPECT_FALSE(categoryMapper.getAlternatives("unlock_law"));
	EXPECT_EQ("adm", *categoryMapper.getCategory("monthly_devotion"));
}

TEST(Mappers_AdvanceCategoryMapperTests, alternativesWithoutCategoryAreWarnedAbout)
{
	std::stringstream input;
	input << "society = { monthly_legitimacy }\n";
	input << "alternatives = { monthly_legitimacy monthly_horde_unity }\n";
	input << "alternatives = { monthly_legitimacy monthly_devotion }\n";
	mappers::AdvanceCategoryMapper categoryMapper;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	categoryMapper.loadMappingRules(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Advance key monthly_horde_unity is among alternatives but in no category. It won't vote."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Advance key monthly_legitimacy is in two alternatives blocks. Keeping it with monthly_legitimacy."));
	EXPECT_EQ("monthly_legitimacy", *categoryMapper.getAlternatives("monthly_devotion"));
}
