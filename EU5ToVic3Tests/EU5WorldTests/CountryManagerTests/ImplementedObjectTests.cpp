#include "CountryManager/ImplementedObject.h"
#include "gtest/gtest.h"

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
