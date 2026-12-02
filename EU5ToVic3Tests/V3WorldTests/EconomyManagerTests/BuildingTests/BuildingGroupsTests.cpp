#include "EconomyManager/Building/BuildingGroup.h"
#include "EconomyManager/Building/BuildingGroups.h"
#include "Loaders/BuildingLoader/BuildingGroupLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

std::shared_ptr<V3::BuildingGroup> makeGroup(const std::string& name, const std::string& definition)
{
	std::stringstream input;
	input << definition;
	auto group = std::make_shared<V3::BuildingGroup>();
	group->loadBuildingGroup(input);
	group->setName(name);
	return group;
}
} // namespace

TEST(V3World_BuildingGroupsTests, GettersReturnNullOptionals)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	const auto parentName = buildingGroups.tryGetParentName("not_a_key0");
	const auto infrastructureCost = buildingGroups.tryGetInfraCost("not_a_key1");

	EXPECT_EQ(std::nullopt, parentName);
	EXPECT_EQ(std::nullopt, infrastructureCost);
}

TEST(V3World_BuildingGroupsTests, BuildingsGroupsSetHierarchyAndCost)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_FALSE(buildingGroups.tryGetParentName("bg_manufacturing"));
	EXPECT_FALSE(buildingGroups.tryGetInfraCost("bg_manufacturing"));

	EXPECT_EQ("bg_manufacturing", buildingGroups.tryGetParentName("bg_light_industry").value());
	EXPECT_DOUBLE_EQ(2, buildingGroups.tryGetInfraCost("bg_light_industry").value());

	EXPECT_EQ("bg_mega_industry", buildingGroups.tryGetParentName("bg_giga_industry").value());
	EXPECT_DOUBLE_EQ(1, buildingGroups.tryGetInfraCost("bg_giga_industry").value());
}

TEST(V3World_BuildingGroupsTests, TopLevelAncestorIsDiscoverable)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_EQ("bg_manufacturing", buildingGroups.getAncestralGroup("bg_giga_industry").value());
}

TEST(V3World_BuildingGroupsTests, TopLevelAncestorReturnsSelf)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_EQ("bg_manufacturing", buildingGroups.getAncestralGroup("bg_manufacturing").value());
}

TEST(V3World_BuildingGroupsTests, InvalidGroupReturnsNullAncestor)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_EQ(std::nullopt, buildingGroups.getAncestralGroup("bg_none"));
}

TEST(V3World_BuildingGroupsTests, UrbanizationLooksThroughHeirarchy)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_EQ(0, buildingGroups.getUrbanization("bg_manufacturing"));
	EXPECT_EQ(20, buildingGroups.getUrbanization("bg_light_industry"));
	EXPECT_EQ(30, buildingGroups.getUrbanization("bg_giga_industry"));
}

TEST(V3World_BuildingGroupsTests, CappingLooksThroughHeirarchy)
{
	V3::BuildingGroupLoader buildingGroupLoader;
	buildingGroupLoader.loadBuildingGroups(modFS);
	const auto buildingGroups = buildingGroupLoader.getBuildingGroups();

	EXPECT_FALSE(*buildingGroups.tryGetIsCapped("bg_ultra_industry")); // from bg_heavy_industry
	EXPECT_TRUE(*buildingGroups.tryGetIsCapped("bg_giga_industry"));	 // from bg_mega_industry, not the uncapped grandparents.
	EXPECT_FALSE(buildingGroups.tryGetIsCapped("bg_none"));
}

TEST(V3World_BuildingGroupsTests, missingParentDoesNotCrash)
{
	V3::BuildingGroups buildingGroups;
	buildingGroups.addBuildingGroup(makeGroup("bg_orphan", "parent_group = bg_removed_by_some_mod\n"));
	buildingGroups.setInfrastructureCosts();
	buildingGroups.setResourceCaps();

	EXPECT_FALSE(buildingGroups.tryGetIsCapped("bg_orphan"));
	EXPECT_FALSE(buildingGroups.tryGetInfraCost("bg_orphan"));
	EXPECT_FALSE(buildingGroups.getAncestralGroup("bg_orphan"));
	EXPECT_FALSE(buildingGroups.getAncestralCategory("bg_orphan"));
	EXPECT_EQ(0, buildingGroups.getUrbanization("bg_orphan"));
}

TEST(V3World_BuildingGroupsTests, parentLoopDoesNotHang)
{
	V3::BuildingGroups buildingGroups;
	buildingGroups.addBuildingGroup(makeGroup("bg_chicken", "parent_group = bg_egg\n"));
	buildingGroups.addBuildingGroup(makeGroup("bg_egg", "parent_group = bg_chicken\n")); // Which came first?
	buildingGroups.setInfrastructureCosts();
	buildingGroups.setResourceCaps();

	EXPECT_FALSE(buildingGroups.tryGetIsCapped("bg_chicken"));
	EXPECT_FALSE(buildingGroups.tryGetInfraCost("bg_chicken"));
	EXPECT_FALSE(buildingGroups.getAncestralGroup("bg_chicken"));
	EXPECT_FALSE(buildingGroups.getAncestralCategory("bg_chicken"));
	EXPECT_FALSE(buildingGroups.usesArableLand("bg_chicken"));
	EXPECT_EQ(0, buildingGroups.getUrbanization("bg_egg"));
}