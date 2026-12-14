#include "WarManager/WarParticipant.h"
#include "gtest/gtest.h"

TEST(EU5World_WarParticipantTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::WarParticipant participant(input);

	EXPECT_FALSE(participant.getCountryID());
	EXPECT_TRUE(participant.getSide().empty());
	EXPECT_TRUE(participant.isActive());
}

TEST(EU5World_WarParticipantTests, firstRequestSetsTheSide)
{
	std::stringstream input;
	input << "= { country=234 all_history={ { request={ reason=Target join_type=Always side=Attacker } joined={ date=1337.4.1 } }";
	input << " { request={ side=Defender } } } status=Active }";
	const EU5::WarParticipant participant(input);

	ASSERT_TRUE(participant.getCountryID());
	EXPECT_EQ(234, *participant.getCountryID());
	EXPECT_EQ("Attacker", participant.getSide());
	EXPECT_TRUE(participant.isActive());
}

TEST(EU5World_WarParticipantTests, statusOtherThanActiveIsACountryThatLeft)
{
	std::stringstream input;
	input << "= { country=234 all_history={ { request={ side=Defender } } } status=Left }";
	const EU5::WarParticipant participant(input);

	EXPECT_EQ("Defender", participant.getSide());
	EXPECT_FALSE(participant.isActive());
}
