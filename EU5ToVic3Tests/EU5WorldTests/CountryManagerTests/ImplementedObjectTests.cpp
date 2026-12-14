#include "CountryManager/ImplementedObject.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_ImplementedObjectTests, objectIsRead)
{
	std::stringstream input;
	input << "= { date=1333.4.1 days=730 object=alsno_stadga }";
	const EU5::ImplementedObject implemented(input);

	ASSERT_TRUE(implemented.getObject());
	EXPECT_EQ("alsno_stadga", *implemented.getObject());
}

TEST(EU5World_ImplementedObjectTests, blockWithoutObjectHasNone)
{
	std::stringstream input;
	input << "= { date=1333.4.1 days=730 }";
	const EU5::ImplementedObject implemented(input);

	EXPECT_FALSE(implemented.getObject());
}

TEST(EU5World_ImplementedObjectTests, emptyObjectIsNone)
{
	std::stringstream input;
	input << "= { date=1333.4.1 object=\"\" }";
	const EU5::ImplementedObject implemented(input);

	EXPECT_FALSE(implemented.getObject());
}

TEST(EU5World_ImplementedObjectTests, loneValueHasNoObject)
{
	std::stringstream input;
	input << "= 7"; // golden_bull=7
	const EU5::ImplementedObject implemented(input);

	EXPECT_FALSE(implemented.getObject());
}

TEST(EU5World_ImplementedObjectTests, listGivesEachObjectOnce)
{
	std::stringstream input;
	input << "= { { date=1333.4.1 days=730 object=alsno_stadga } { object=nobles_land_rights } { object=alsno_stadga } }";

	EXPECT_THAT(EU5::getImplementedObjects(input), testing::UnorderedElementsAre("alsno_stadga", "nobles_land_rights"));
}

TEST(EU5World_ImplementedObjectTests, listSkipsEntriesWithoutObjects)
{
	std::stringstream input;
	input << "= { { date=1333.4.1 } { object=\"\" } { object=auxilium_et_consilium } }";

	EXPECT_THAT(EU5::getImplementedObjects(input), testing::UnorderedElementsAre("auxilium_et_consilium"));
}

TEST(EU5World_ImplementedObjectTests, emptyListGivesNothing)
{
	std::stringstream input;
	input << "= { }";

	EXPECT_TRUE(EU5::getImplementedObjects(input).empty());
}
