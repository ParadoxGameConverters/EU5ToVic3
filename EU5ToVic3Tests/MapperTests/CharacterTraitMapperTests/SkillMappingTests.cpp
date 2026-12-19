#include "CharacterTraitMapper/SkillMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_SkillMappingTests, RulerTraitCanBeMatchedByPrimary)
{
	std::stringstream input;
	input << "sum = 10 prim = adm trait = theTrait";
	const mappers::SkillMapping mapping(input);

	const auto& match = mapping.matchTrait({5, 3, 3}); // sum 11, passes adm primary.

	ASSERT_TRUE(match);
	EXPECT_EQ("theTrait", *match);
}

TEST(Mappers_SkillMappingTests, RulerTraitWillFailForWrongPrimary)
{
	std::stringstream input;
	input << "sum = 10 prim = adm trait = theTrait";
	const mappers::SkillMapping mapping(input);

	const auto& match = mapping.matchTrait({3, 3, 5}); // sum 11, fails adm primary.

	EXPECT_FALSE(match);
}

TEST(Mappers_SkillMappingTests, RulerTraitWillFailForSubCount)
{
	std::stringstream input;
	input << "sum = 10 prim = adm trait = theTrait";
	const mappers::SkillMapping mapping(input);

	const auto& match = mapping.matchTrait({2, 1, 1}); // sum 4, fails sum.

	EXPECT_FALSE(match);
}

TEST(Mappers_SkillMappingTests, RulerTraitCanBeMatchedGenerallyBySum)
{
	std::stringstream input;
	input << "sum = 10 trait = theTrait";
	const mappers::SkillMapping mapping(input);

	const auto& match = mapping.matchTrait({5, 3, 3}); // sum 11, passes sum.

	ASSERT_TRUE(match);
	EXPECT_EQ("theTrait", *match);
}

TEST(Mappers_SkillMappingTests, RulerTraitWillFailForGeneralSubCount)
{
	std::stringstream input;
	input << "sum = 10 trait = theTrait";
	const mappers::SkillMapping mapping(input);

	const auto& match = mapping.matchTrait({1, 1, 2}); // sum 4, fails sum.

	EXPECT_FALSE(match);
}

TEST(Mappers_SkillMappingTests, PrimaryMustBeatBothOthersOutright)
{
	std::stringstream input;
	input << "sum = 10 prim = dip trait = theTrait";
	const mappers::SkillMapping mapping(input);

	EXPECT_TRUE(mapping.matchTrait({4, 5, 4}));
	EXPECT_FALSE(mapping.matchTrait({5, 5, 4})); // a tie with adm is no lead.
}

TEST(Mappers_SkillMappingTests, UnknownPrimaryOrSkillCountNeverMatches)
{
	std::stringstream input;
	input << "sum = 10 prim = fir trait = theTrait";
	const mappers::SkillMapping mapping(input);
	std::stringstream input2;
	input2 << "sum = 10 prim = adm trait = theTrait";
	const mappers::SkillMapping mapping2(input2);

	EXPECT_FALSE(mapping.matchTrait({9, 1, 1}));
	EXPECT_FALSE(mapping2.matchTrait({9, 1, 1, 1})); // skills come as adm, dip, mil only.
}
