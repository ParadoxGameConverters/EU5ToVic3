#include "AdvanceLoader/AdvanceEntry.h"
#include "gtest/gtest.h"

TEST(EU5World_AdvanceEntryTests, advanceOfNoAgeOrVotesIsAnOldSocietyAdvance)
{
	std::stringstream input;
	input << "= { icon = something }";
	const EU5::AdvanceEntry advance(input);

	EXPECT_EQ(1, advance.getAge());
	EXPECT_EQ("adm", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, ageIsReadFromItsNumber)
{
	std::stringstream input;
	input << "= { age = age_2_renaissance }";
	std::stringstream modInput;
	modInput << "= { age = age_12_far_future }";
	std::stringstream brokenInput;
	brokenInput << "= { age = age_of_nothing }";

	EXPECT_EQ(2, EU5::AdvanceEntry(input).getAge());
	EXPECT_EQ(12, EU5::AdvanceEntry(modInput).getAge());
	EXPECT_EQ(1, EU5::AdvanceEntry(brokenInput).getAge());
}

TEST(EU5World_AdvanceEntryTests, declaredCategoryBeatsVotes)
{
	std::stringstream input;
	input << "= { age = age_6_revolutions for = adm unlock_unit = a_pikemen army_morale = 0.05 }";
	const EU5::AdvanceEntry advance(input);

	EXPECT_EQ("adm", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, votesDecideTheCategory)
{
	std::stringstream militaryInput;
	militaryInput << "= { unlock_unit = a_pikemen army_morale = 0.05 global_production = 0.1 }";
	std::stringstream productionInput;
	productionInput << "= { unlock_building = b_market global_trade_power = 0.1 army_morale = 0.05 }";

	EXPECT_EQ("mil", EU5::AdvanceEntry(militaryInput).getCategory());
	EXPECT_EQ("dip", EU5::AdvanceEntry(productionInput).getCategory());
}

TEST(EU5World_AdvanceEntryTests, drawGoesToWar)
{
	std::stringstream input;
	input << "= { army_morale = 0.05 global_production = 0.1 }";
	const EU5::AdvanceEntry advance(input);

	EXPECT_EQ("mil", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, unknownDeclaredCategoryLeavesItToVotes)
{
	std::stringstream input;
	input << "= { for = nobody unlock_building = b_market }";
	const EU5::AdvanceEntry advance(input);

	EXPECT_EQ("dip", advance.getCategory());
}

TEST(EU5World_AdvanceEntryTests, loneValueIsNoAdvance)
{
	std::stringstream input;
	input << "= 5"; // @x = 5
	const EU5::AdvanceEntry advance(input);

	EXPECT_TRUE(advance.foundScalar());
}
