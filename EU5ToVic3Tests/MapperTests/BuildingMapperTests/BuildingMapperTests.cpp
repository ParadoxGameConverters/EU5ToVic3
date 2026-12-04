#include "BuildingMapper/BuildingMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_BuildingMapperTests, RulesCanBeLoaded)
{
	mappers::BuildingMapper mapper;

	EXPECT_TRUE(mapper.getVic3Buildings("wharf").empty());

	mapper.loadBuildingMappings("TestFiles/configurables/economy/buildings_map.txt");

	EXPECT_THAT(mapper.getVic3Buildings("wharf"), testing::UnorderedElementsAre("building_fishing_wharf"));
	EXPECT_THAT(mapper.getVic3Buildings("fishing_village"), testing::UnorderedElementsAre("building_fishing_wharf"));
	EXPECT_THAT(mapper.getVic3Buildings("paper_guild"), testing::UnorderedElementsAre("building_glassworks", "building_paper_mill", "building_logging_camp"));
	EXPECT_THAT(mapper.getVic3BuildingsForRawMaterial("fish"), testing::UnorderedElementsAre("building_fishing_wharf"));
}

TEST(Mappers_BuildingMapperTests, UnmappedBuildingsAndRawMaterialsGiveNothing)
{
	std::stringstream input;
	input << "link = { eu5 = brewery vic3 = { building_food_industry } }\n";
	mappers::BuildingMapper mapper;
	mapper.loadBuildingMappings(input);

	EXPECT_TRUE(mapper.getVic3Buildings("temple").empty()); // temples have no Vic3 home, and that's fine.
	EXPECT_TRUE(mapper.getVic3BuildingsForRawMaterial("salt").empty());
	EXPECT_TRUE(mapper.getVic3BuildingsForRawMaterial("brewery").empty()); // a building is not a raw material.
}

TEST(Mappers_BuildingMapperTests, LinksForTheSameEU5BuildingAddUp)
{
	std::stringstream input;
	input << "link = { eu5 = winery vic3 = { building_vineyard } }\n";
	input << "link = { eu5 = winery eu5 = brewery vic3 = { building_food_industry } }\n"; // winery shows up twice.
	mappers::BuildingMapper mapper;
	mapper.loadBuildingMappings(input);

	EXPECT_THAT(mapper.getVic3Buildings("winery"), testing::UnorderedElementsAre("building_vineyard", "building_food_industry"));
	EXPECT_THAT(mapper.getVic3Buildings("brewery"), testing::UnorderedElementsAre("building_food_industry"));
}
