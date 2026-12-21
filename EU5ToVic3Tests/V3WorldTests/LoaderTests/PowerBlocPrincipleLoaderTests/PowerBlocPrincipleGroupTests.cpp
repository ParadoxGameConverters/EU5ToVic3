#include "Loaders/PowerBlocPrincipleLoader/PowerBlocPrincipleGroup.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_PowerBlocPrincipleGroupTests, PrimitivesDefaultToBlank)
{
	std::stringstream input;
	const V3::PowerBlocPrincipleGroup group(input);

	EXPECT_TRUE(group.getPrimaryIdentity().empty());
	EXPECT_TRUE(group.getLevels().empty());
}

TEST(V3World_PowerBlocPrincipleGroupTests, IdentityAndLevelsCanBeRead)
{
	std::stringstream input;
	input << "= {\n";
	input << "\tprimary_for_identity = identity_sovereign_empire\n";
	input << "\tlevels = { principle_vassalization_1 principle_vassalization_2 principle_vassalization_3 }\n";
	input << "\tblocked_for_identities = { identity_trade_league }\n";
	input << "}";
	const V3::PowerBlocPrincipleGroup group(input);

	EXPECT_EQ("identity_sovereign_empire", group.getPrimaryIdentity());
	EXPECT_THAT(group.getLevels(), testing::ElementsAre("principle_vassalization_1", "principle_vassalization_2", "principle_vassalization_3"));
}

TEST(V3World_PowerBlocPrincipleGroupTests, GroupsNeedNotBePrimaryForAnyIdentity)
{
	std::stringstream input("= { levels = { principle_construction_1 } }");
	const V3::PowerBlocPrincipleGroup group(input);

	EXPECT_TRUE(group.getPrimaryIdentity().empty());
	EXPECT_THAT(group.getLevels(), testing::ElementsAre("principle_construction_1"));
}
