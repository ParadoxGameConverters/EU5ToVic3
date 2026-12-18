#include "UnitTypeLoader/UnitCategory.h"
#include "gtest/gtest.h"

TEST(EU5World_UnitCategoryTests, categoriesThatAreNoArmyAreNaval)
{
	std::stringstream input("is_army = no build_time = 30");
	const EU5::UnitCategory category(input);

	EXPECT_TRUE(category.isNaval());
}

TEST(EU5World_UnitCategoryTests, armyCategoriesAreNotNaval)
{
	std::stringstream input("is_army = yes assault = yes");
	const EU5::UnitCategory category(input);

	EXPECT_FALSE(category.isNaval());
}

TEST(EU5World_UnitCategoryTests, categoriesThatDontSayCountAsArmy)
{
	std::stringstream input("assault = yes");
	const EU5::UnitCategory category(input);

	EXPECT_FALSE(category.isNaval());
}
