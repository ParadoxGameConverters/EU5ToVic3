#include "AdvanceLoader/AdvanceEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
mappers::AdvanceCategoryMapper prepCategories()
{
	std::stringstream input;
	input << "military = { unlock_unit land_morale_modifier discipline }\n";
	input << "production = { unlock_building global_merchant_power global_production_efficiency }\n";
	input << "society = { unlock_law monthly_legitimacy monthly_republican_tradition monthly_devotion global_max_literacy }\n";
	input << "ignore = { icon requires }\n";
	input << "alternatives = { monthly_legitimacy monthly_republican_tradition monthly_devotion }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(input);
	return categoryMapper;
}
} // namespace

TEST(EU5World_AdvanceEntryTests, advanceOfNoAgeOrVotesIsAnOldSocietyAdvance)
{
	std::stringstream input;
	input << "= { icon = something }";
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ(1, advance.getAge());
	EXPECT_EQ("adm", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, ageIsReadFromItsNumber)
{
	const auto categoryMapper = prepCategories();
	std::stringstream input;
	input << "= { age = age_2_renaissance }";
	std::stringstream modInput;
	modInput << "= { age = age_12_far_future }";
	std::stringstream brokenInput;
	brokenInput << "= { age = age_of_nothing }";
	std::stringstream bareInput;
	bareInput << "= { age = age_7 }";
	std::stringstream zeroInput;
	zeroInput << "= { age = age_0_before_time }";
	std::stringstream ordinalInput;
	ordinalInput << "= { age = age_3rd_discovery }";

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	EXPECT_EQ(2, EU5::AdvanceEntry(input, categoryMapper).getAge());
	EXPECT_EQ(12, EU5::AdvanceEntry(modInput, categoryMapper).getAge());
	EXPECT_EQ(1, EU5::AdvanceEntry(brokenInput, categoryMapper).getAge());
	EXPECT_EQ(7, EU5::AdvanceEntry(bareInput, categoryMapper).getAge());
	EXPECT_EQ(1, EU5::AdvanceEntry(zeroInput, categoryMapper).getAge());
	EXPECT_EQ(1, EU5::AdvanceEntry(ordinalInput, categoryMapper).getAge());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Advance age age_of_nothing is not age_<number>_<name>. Counting it as age 1."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Advance age age_3rd_discovery is not"));
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("age_2_renaissance")));
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("age_7")));
}

TEST(EU5World_AdvanceEntryTests, declaredCategoryBeatsVotes)
{
	std::stringstream input;
	input << "= { age = age_6_revolutions for = adm unlock_unit = a_pikemen land_morale_modifier = 0.05 }";
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ("adm", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, mostVotesWin)
{
	const auto categoryMapper = prepCategories();
	std::stringstream militaryInput;
	militaryInput << "= { unlock_unit = a_pikemen land_morale_modifier = 0.05 global_merchant_power = 0.1 }";
	std::stringstream productionInput;
	productionInput << "= { unlock_building = market unlock_building = mill land_morale_modifier = 0.05 }"; // every key counts, repeats too.
	std::stringstream societyInput;
	societyInput << "= { unlock_law = press_law monthly_legitimacy = 0.05 discipline = 0.05 }";

	EXPECT_EQ("mil", EU5::AdvanceEntry(militaryInput, categoryMapper).getCategory());
	EXPECT_EQ("dip", EU5::AdvanceEntry(productionInput, categoryMapper).getCategory());
	EXPECT_EQ("adm", EU5::AdvanceEntry(societyInput, categoryMapper).getCategory());
}

TEST(EU5World_AdvanceEntryTests, drawsGoToWarThenToMoney)
{
	const auto categoryMapper = prepCategories();
	std::stringstream allInput;
	allInput << "= { discipline = 0.05 global_production_efficiency = 0.1 global_max_literacy = 5 }";
	std::stringstream peacefulInput;
	peacefulInput << "= { global_production_efficiency = 0.1 global_max_literacy = 5 }";

	EXPECT_EQ("mil", EU5::AdvanceEntry(allInput, categoryMapper).getCategory());
	EXPECT_EQ("dip", EU5::AdvanceEntry(peacefulInput, categoryMapper).getCategory());
}

TEST(EU5World_AdvanceEntryTests, unknownDeclaredCategoryLeavesItToVotes)
{
	std::stringstream input;
	input << "= { for = nobody unlock_building = market }";
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ("dip", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, unknownKeysDontVoteAndAreNoted)
{
	std::stringstream input;
	input << "= { icon = x requires = y space_program = 1 unlock_unit = rocket }"; // icon and requires are ignored, not unknown.
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ("mil", advance.getCategory());
	EXPECT_THAT(advance.getUnknownKeys(), testing::ElementsAre("space_program"));
}

TEST(EU5World_AdvanceEntryTests, loneValueIsNoAdvance)
{
	std::stringstream input;
	input << "= 5"; // @x = 5
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_TRUE(advance.foundScalar());
}

TEST(EU5World_AdvanceEntryTests, alternativesVoteOnceTogether)
{
	// One infantry bonus, and legitimacy for monarchies, republican tradition for republics, devotion for theocracies.
	std::stringstream input;
	input << "{ land_morale_modifier = 0.05 monthly_legitimacy = 0.1 monthly_republican_tradition = 0.1 monthly_devotion = 0.1 }";
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ("mil", advance.getCategory()); // 1 to 1, and war wins draws
}

TEST(EU5World_AdvanceEntryTests, alternativesStillVoteForTheirCategory)
{
	std::stringstream input;
	input << "{ monthly_republican_tradition = 0.1 monthly_devotion = 0.1 }";
	const EU5::AdvanceEntry advance(input, prepCategories());

	EXPECT_EQ("adm", advance.getCategory());
}
