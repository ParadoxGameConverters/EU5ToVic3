#include "Loaders/PowerBlocPrincipleLoader/PowerBlocPrincipleLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_PowerBlocPrincipleLoaderTests, IdentitiesStartWithTheFirstLevelOfTheirFirstPrimaryGroup)
{
	std::stringstream input;
	input << "principle_group_vassalization = { primary_for_identity = identity_sovereign_empire levels = { principle_vassalization_1 "
				"principle_vassalization_2 } }\n";
	input << "principle_group_exploit_members = { primary_for_identity = identity_sovereign_empire levels = { principle_exploit_members_1 } }\n";
	input << "principle_group_construction = { levels = { principle_construction_1 } }\n";
	input << "principle_group_empty = { primary_for_identity = identity_religious levels = { } }\n";
	V3::PowerBlocPrincipleLoader loader;
	loader.loadPrincipleGroups(input);

	EXPECT_EQ("principle_vassalization_1", loader.getPrimaryPrinciple("identity_sovereign_empire"));
	EXPECT_FALSE(loader.getPrimaryPrinciple("identity_religious"));
	EXPECT_FALSE(loader.getPrimaryPrinciple("identity_trade_league"));
	EXPECT_EQ(1, loader.getPrimaryPrinciples().size());
}
