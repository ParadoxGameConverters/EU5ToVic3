#include "ProvinceManager/EU5Pop.h"
#include "gtest/gtest.h"

TEST(EU5World_PopTests, primitivesDefaultToBlank)
{
	const EU5::Pop pop;

	EXPECT_TRUE(pop.getType().empty());
	EXPECT_TRUE(pop.getEstate().empty());
	EXPECT_TRUE(pop.getStatus().empty());
	EXPECT_TRUE(pop.getCulture().empty());
	EXPECT_TRUE(pop.getReligion().empty());
	EXPECT_FALSE(pop.getCultureID());
	EXPECT_FALSE(pop.getReligionID());
	EXPECT_DOUBLE_EQ(0, pop.getSize());
	EXPECT_DOUBLE_EQ(0, pop.getLiteracy());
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

TEST(EU5World_PopTests, savePopCanBeParsed)
{
	// Straight out of population={ database={ 5={...} } }. Culture and religion are IDs.
	std::stringstream input;
	input << "type=peasants\n";
	input << "estate=peasants_estate\n";
	input << "culture=1851\n";
	input << "status=Primary\n";
	input << "religion=12\n";
	input << "satisfaction=0.89405\n";
	input << "size=17.13552\n";
	input << "literacy=13\n";
	input << "goods=0.93333\n";
	input << "price=0.02936\n";
	input << "missing={ demand=pop_demand fruit=0.05723 }\n";
	const EU5::Pop pop(input);

	EXPECT_EQ("peasants", pop.getType());
	EXPECT_EQ("peasants_estate", pop.getEstate());
	EXPECT_EQ("Primary", pop.getStatus());
	EXPECT_EQ(1851, *pop.getCultureID());
	EXPECT_EQ(12, *pop.getReligionID());
	EXPECT_TRUE(pop.getCulture().empty()); // That's for the linker.
	EXPECT_TRUE(pop.getReligion().empty());
	EXPECT_DOUBLE_EQ(17.13552, pop.getSize()); // 17 thousand peasants.
	EXPECT_DOUBLE_EQ(13, pop.getLiteracy());
}

TEST(EU5World_PopTests, zeroIDsAreRealIDs)
{
	// Culture 0 is dakelh, religion 0 whatever comes first. Neither is "nothing".
	std::stringstream input;
	input << "culture=0 religion=0\n";
	const EU5::Pop pop(input);

	ASSERT_TRUE(pop.getCultureID());
	ASSERT_TRUE(pop.getReligionID());
	EXPECT_EQ(0, *pop.getCultureID());
	EXPECT_EQ(0, *pop.getReligionID());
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
