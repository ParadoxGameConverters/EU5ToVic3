#include "Helpers/LocKeyRegistry.h"
#include "gtest/gtest.h"

TEST(Helpers_LocKeyRegistryTests, keysAreHashedAsVic3Does)
{
	// Vic3 1.15.3 error.log: "Localization key hash collision. Key 'sn_constitution' and 'R10' have the same hash: 1606710141."
	EXPECT_EQ(1606710141U, helpers::locKeyHash("sn_constitution"));
	EXPECT_EQ(1606710141U, helpers::locKeyHash("R10"));
	// And "Key 'MNP' and 'dyn_et_Kupine' have the same hash: 3682005025."
	EXPECT_EQ(3682005025U, helpers::locKeyHash("MNP"));
	EXPECT_EQ(3682005025U, helpers::locKeyHash("dyn_et_Kupine"));
	// MurmurHash3's own test values.
	EXPECT_EQ(0U, helpers::locKeyHash(""));
	EXPECT_EQ(0x2E4FF723U, helpers::locKeyHash("The quick brown fox jumps over the lazy dog"));
}

TEST(Helpers_LocKeyRegistryTests, keysThatWouldTakeAnotherOnesPlaceAreNotFree)
{
	helpers::LocKeyRegistry registry;
	registry.addKey("sn_constitution");

	EXPECT_FALSE(registry.isFree("sn_constitution"));
	EXPECT_FALSE(registry.isFree("R10"));
	EXPECT_TRUE(registry.isFree("R11"));
}

TEST(Helpers_LocKeyRegistryTests, claimedKeysStepAsideAndStayPut)
{
	helpers::LocKeyRegistry registry;
	registry.addKey("sn_constitution");

	EXPECT_EQ("R10_", registry.claim("R10"));
	EXPECT_EQ("R10_", registry.claim("R10")); // asked again, same answer
	EXPECT_EQ("R11", registry.claim("R11"));
	EXPECT_FALSE(registry.isFree("R11")); // claimed keys are taken for everyone else
}
