#include "Loaders/SubjectTypeLoader/SubjectType.h"
#include "gtest/gtest.h"

TEST(V3World_SubjectTypeTests, SubjectsStartNoPlaysByDefault)
{
	std::stringstream input;
	const V3::SubjectType subjectType(input);

	EXPECT_FALSE(subjectType.canStartOwnDiplomaticPlays());
}

TEST(V3World_SubjectTypeTests, PlaysCanBeAllowed)
{
	std::stringstream input("= { can_start_own_diplomatic_plays = yes }");
	const V3::SubjectType subjectType(input);

	EXPECT_TRUE(subjectType.canStartOwnDiplomaticPlays());
}

TEST(V3World_SubjectTypeTests, AnythingButYesForbidsPlays)
{
	std::stringstream input("= { can_start_own_diplomatic_plays = no }");
	const V3::SubjectType subjectType(input);

	EXPECT_FALSE(subjectType.canStartOwnDiplomaticPlays());
}

TEST(V3World_SubjectTypeTests, OtherKeysAreIgnored)
{
	std::stringstream input;
	input << "= {\n";
	input << "\tdiplomatic_actions = { action_increase_autonomy }\n";
	input << "\tcan_start_own_diplomatic_plays = yes\n";
	input << "\tannexation_min_years = 10\n";
	input << "}";
	const V3::SubjectType subjectType(input);

	EXPECT_TRUE(subjectType.canStartOwnDiplomaticPlays());
}
