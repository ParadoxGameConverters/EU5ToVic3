#include "BuildingMapper/BuildingMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_BuildingMappingTests, EmptyInputCreatesEmptyDefault)
{
	std::stringstream input;
	input << "";
	const mappers::BuildingMapping buildingMapping(input);

	EXPECT_TRUE(buildingMapping.getVic3Buildings().empty());
	EXPECT_TRUE(buildingMapping.getEU5Buildings().empty());
	EXPECT_TRUE(buildingMapping.getRawMaterials().empty());
}

TEST(Mappers_BuildingMappingTests, RulesCanBeLoaded)
{
	std::stringstream input;
	input << "eu5 = cloth_guild eu5 = fine_cloth_guild raw = wool vic3 = { building_1 building_2 }\n";

	const mappers::BuildingMapping buildingMapping(input);

	EXPECT_THAT(buildingMapping.getVic3Buildings(), testing::UnorderedElementsAre("building_1", "building_2"));
	EXPECT_THAT(buildingMapping.getEU5Buildings(), testing::UnorderedElementsAre("cloth_guild", "fine_cloth_guild"));
	EXPECT_THAT(buildingMapping.getRawMaterials(), testing::UnorderedElementsAre("wool"));
}

TEST(Mappers_BuildingMappingTests, GarbageIsIgnored)
{
	std::stringstream input;
	input << "eu5 = brewery nonsense = { 1 2 3 } vic3 = { building_food_industry } 123=none\n";

	const mappers::BuildingMapping buildingMapping(input);

	EXPECT_THAT(buildingMapping.getVic3Buildings(), testing::UnorderedElementsAre("building_food_industry"));
	EXPECT_THAT(buildingMapping.getEU5Buildings(), testing::UnorderedElementsAre("brewery"));
}
