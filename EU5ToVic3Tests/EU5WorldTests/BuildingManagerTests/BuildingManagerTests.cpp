#include "BuildingManager/BuildingManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_BuildingTests, primitivesDefaultToBlank)
{
	const EU5::Building building;

	EXPECT_EQ(0, building.getID());
	EXPECT_TRUE(building.getType().empty());
	EXPECT_EQ(1, building.getLevel());
	EXPECT_FALSE(building.getLocationID());
	EXPECT_FALSE(building.getOwnerID());
}

TEST(EU5World_BuildingTests, saveBuildingCanBeParsed)
{
	std::stringstream input;
	input << "type=temple\n";
	input << "level=2\n";
	input << "employed=0.05\n";
	input << "upkeep=0.05367\n";
	input << "location=1\n";
	input << "owner=3\n";
	input << "establishment_progress=0\n";
	input << "temple_maintenance={ missing={ demand=temple_maintenance glass=0.013 } input=0.83333 }\n";
	const EU5::Building building(input, 1);

	EXPECT_EQ(1, building.getID());
	EXPECT_EQ("temple", building.getType());
	EXPECT_EQ(2, building.getLevel());
	EXPECT_EQ(1, *building.getLocationID());
	EXPECT_EQ(3, *building.getOwnerID());
}

TEST(EU5World_BuildingManagerTests, buildingsCanBeLoaded)
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={ type=brewery level=1 location=1 owner=3 }\n";
	input << "\t1={ type=temple level=1 location=1 owner=3 }\n";
	input << "\t2=none\n";						  // demolished.
	input << "\t3={ level=1 location=1 }\n"; // a building of no particular kind.
	input << "}\n";

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	EU5::BuildingManager buildingManager;
	buildingManager.loadBuildings(input);
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(2, buildingManager.getBuildings().size());
	EXPECT_EQ("brewery", buildingManager.getBuildings().at(0)->getType());
	EXPECT_EQ("temple", buildingManager.getBuildings().at(1)->getType());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Building 3 has no type. Dropping it."));
}
