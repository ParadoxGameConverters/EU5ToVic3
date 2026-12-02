#include "ProvinceManager/EU5Pop.h"
#include "gtest/gtest.h"

TEST(EU5World_PopTests, primitivesDefaultToBlank)
{
	const EU5::Pop pop;

	EXPECT_TRUE(pop.getType().empty());
	EXPECT_TRUE(pop.getCulture().empty());
	EXPECT_TRUE(pop.getReligion().empty());
	EXPECT_DOUBLE_EQ(0, pop.getSize());
}

TEST(EU5World_PopTests, popCanBeParsed)
{
	std::stringstream input;
	input << "type = peasants\n";
	input << "culture = swedish\n";
	input << "religion = catholic\n";
	input << "size = 12.345\n";
	input << "satisfaction = 0.5\n"; // we don't care for this, yet.
	const EU5::Pop pop(input);

	EXPECT_EQ("peasants", pop.getType());
	EXPECT_EQ("swedish", pop.getCulture());
	EXPECT_EQ("catholic", pop.getReligion());
	EXPECT_DOUBLE_EQ(12.345, pop.getSize());
}

TEST(EU5World_PopTests, popCanBeConstructedDirectly)
{
	const EU5::Pop pop("slaves", "yoruba", "yoruba_religion", 3);

	EXPECT_EQ("slaves", pop.getType());
	EXPECT_EQ("yoruba", pop.getCulture());
	EXPECT_EQ("yoruba_religion", pop.getReligion());
	EXPECT_DOUBLE_EQ(3, pop.getSize());
}

TEST(EU5World_PopTests, demographicsAndSizeCanBeChanged)
{
	EU5::Pop pop("peasants", "swedish", "catholic", 3);
	pop.setCulture("finnish");
	pop.setReligion("orthodox");
	pop.setSize(1.5);

	EXPECT_EQ("finnish", pop.getCulture());
	EXPECT_EQ("orthodox", pop.getReligion());
	EXPECT_DOUBLE_EQ(1.5, pop.getSize());
}
