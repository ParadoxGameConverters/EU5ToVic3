#include "UnitTypeLoader/UnitTypeLoader.h"
#include "gtest/gtest.h"

TEST(EU5World_UnitTypeLoaderTests, CategoriesAreFoundUpTheCopyChain)
{
	std::stringstream input;
	input << "a_light_infantry = { category = army_light_infantry }\n";
	input << "a_age_5_absolutism_light_infantry = { copy_from = a_light_infantry combat = { x = 1 } }\n";
	input << "a_hunters = { copy_from = a_age_5_absolutism_light_infantry }\n";
	input << "n_galleon = { category = navy_heavy_ship }\n";
	EU5::UnitTypeLoader loader;
	loader.loadUnitTypes(input);

	EXPECT_EQ(4, loader.getUnitTypeCount());
	EXPECT_EQ("army_light_infantry", loader.getCategory("a_light_infantry"));
	EXPECT_EQ("army_light_infantry", loader.getCategory("a_hunters"));
	EXPECT_EQ("navy_heavy_ship", loader.getCategory("n_galleon"));
	EXPECT_FALSE(loader.getCategory("a_nonsense"));
}

TEST(EU5World_UnitTypeLoaderTests, OwnCategoryWinsOverCopiedOne)
{
	std::stringstream input;
	input << "a_light_infantry = { category = army_light_infantry }\n";
	input << "a_dragoons = { copy_from = a_light_infantry category = army_light_cavalry }\n";
	EU5::UnitTypeLoader loader;
	loader.loadUnitTypes(input);

	EXPECT_EQ("army_light_cavalry", loader.getCategory("a_dragoons"));
}

TEST(EU5World_UnitTypeLoaderTests, CopyLoopsGiveNothing)
{
	std::stringstream input;
	input << "a_one = { copy_from = a_two }\n";
	input << "a_two = { copy_from = a_one }\n";
	EU5::UnitTypeLoader loader;
	loader.loadUnitTypes(input);

	EXPECT_FALSE(loader.getCategory("a_one"));
}

TEST(EU5World_UnitTypeLoaderTests, CopiesFollowTheTypeTheyCopyWhenAModChangesIt)
{
	std::stringstream vanilla;
	vanilla << "a_light_infantry = { category = army_light_infantry }\n";
	vanilla << "a_hunters = { copy_from = a_light_infantry }\n";
	std::stringstream mod;
	mod << "a_light_infantry = { category = army_heavy_infantry }\n";
	EU5::UnitTypeLoader loader;
	loader.loadUnitTypes(vanilla);
	loader.loadUnitTypes(mod);

	EXPECT_EQ("army_heavy_infantry", loader.getCategory("a_hunters"));
}
