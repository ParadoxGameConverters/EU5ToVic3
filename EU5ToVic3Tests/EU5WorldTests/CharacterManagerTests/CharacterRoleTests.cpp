#include "CharacterManager/CharacterRole.h"
#include "gtest/gtest.h"

TEST(EU5World_CharacterRoleTests, roleWithoutEndIsHeld)
{
	std::stringstream input;
	input << "= { type=GENERAL start=1820.12.18 }";
	const EU5::CharacterRole role(input);

	EXPECT_EQ("GENERAL", role.getType());
	EXPECT_FALSE(role.hasEnded());
}

TEST(EU5World_CharacterRoleTests, roleWithEndHasEnded)
{
	std::stringstream input;
	input << "= { type=ADMIRAL start=1810.10.9 end=1820.8.20 days=3606 }";
	const EU5::CharacterRole role(input);

	EXPECT_EQ("ADMIRAL", role.getType());
	EXPECT_TRUE(role.hasEnded());
}
