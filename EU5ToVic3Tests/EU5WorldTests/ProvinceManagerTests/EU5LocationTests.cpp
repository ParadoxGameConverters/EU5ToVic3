#include "ProvinceManager/EU5Location.h"
#include "gtest/gtest.h"
#include <cmath>
#include <gmock/gmock-matchers.h>
#include <limits>
using testing::UnorderedElementsAre;

TEST(EU5World_LocationTests, PrimitivesDefaultToBlank)
{
	const EU5::Location theLocation;

	EXPECT_EQ(0, theLocation.getID());
	EXPECT_TRUE(theLocation.getName().empty());
	EXPECT_EQ(0, theLocation.getOwnerID());
	EXPECT_EQ(0, theLocation.getControllerID());
	EXPECT_EQ(0, theLocation.getDevelopment());
	EXPECT_TRUE(theLocation.getLanguage().empty());
	EXPECT_TRUE(theLocation.getDialect().empty());
	EXPECT_TRUE(theLocation.getRank().empty());
	EXPECT_TRUE(theLocation.getCoreIDs().empty());
}

TEST(EU5World_LocationTests, primitivesCanBeSet)
{
	EU5::Location theLocation(99, "theName");

	EXPECT_EQ(99, theLocation.getID());
	EXPECT_EQ("theName", theLocation.getName());

	std::stringstream input;
	input << "owner = 1\n";
	input << "controller = 2\n";
	input << "development = 3.5\n";
	input << "language = theLanguage\n";
	input << "dialect = theDialect\n";
	input << "rank = city\n";
	input << "cores = { 8 9 0 }\n";
	theLocation.parseData(input);

	EXPECT_EQ(1, theLocation.getOwnerID());
	EXPECT_EQ(2, theLocation.getControllerID());
	EXPECT_DOUBLE_EQ(3.5, theLocation.getDevelopment());
	EXPECT_EQ("theLanguage", theLocation.getLanguage());
	EXPECT_EQ("theDialect", theLocation.getDialect());
	EXPECT_EQ("city", theLocation.getRank());
	EXPECT_THAT(theLocation.getCoreIDs(), testing::UnorderedElementsAre(8, 9, 0));
}

TEST(EU5World_LocationTests, linkedDataDefaultsToBlank)
{
	const EU5::Location theLocation;

	EXPECT_TRUE(theLocation.getOwnerTag().empty());
	EXPECT_TRUE(theLocation.getCores().empty());
	EXPECT_TRUE(theLocation.getPops().empty());
	EXPECT_TRUE(theLocation.getBuildings().empty());
	EXPECT_TRUE(theLocation.getCapitals().empty());
	EXPECT_FALSE(theLocation.isSea());
	EXPECT_DOUBLE_EQ(0, theLocation.getPopulation());
	EXPECT_DOUBLE_EQ(0, theLocation.getLocationWeight());
}

TEST(EU5World_LocationTests, linkedDataCanBeSet)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.setOwnerTag("SWE");
	theLocation.addCore("SWE");
	theLocation.addCore("DAN");
	theLocation.addPop(EU5::Pop("burghers", "swedish", "catholic", 2.5));
	theLocation.addBuilding("marketplace");
	theLocation.addCapital("SWE");
	theLocation.setSea();

	EXPECT_EQ("SWE", theLocation.getOwnerTag());
	EXPECT_THAT(theLocation.getCores(), UnorderedElementsAre("SWE", "DAN"));
	ASSERT_EQ(1, theLocation.getPops().size());
	EXPECT_EQ("swedish", theLocation.getPops()[0].getCulture());
	EXPECT_THAT(theLocation.getBuildings(), UnorderedElementsAre("marketplace"));
	EXPECT_THAT(theLocation.getCapitals(), UnorderedElementsAre("SWE"));
	EXPECT_TRUE(theLocation.isSea());
}

TEST(EU5World_LocationTests, populationSumsPopSizes)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.addPop(EU5::Pop("burghers", "swedish", "catholic", 2.5));
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", 10));
	theLocation.addPop(EU5::Pop("peasants", "finnish", "catholic", 1.5));

	EXPECT_DOUBLE_EQ(14, theLocation.getPopulation());
}

TEST(EU5World_LocationTests, populationIgnoresGarbageSizes)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", 10));
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", -5));													 // negative people don't exist.
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", std::nan("")));									 // neither do NaN people.
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", std::numeric_limits<double>::infinity())); // nor infinite ones.

	EXPECT_DOUBLE_EQ(10, theLocation.getPopulation());
}

TEST(EU5World_LocationTests, weightIsPopulation)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.setDevelopment(50);
	theLocation.addPop(EU5::Pop("peasants", "swedish", "catholic", 10));

	EXPECT_DOUBLE_EQ(10, theLocation.getLocationWeight()); // people trump development.
}

TEST(EU5World_LocationTests, weightFallsBackToDevelopmentForEmptyLocations)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.setDevelopment(50);

	EXPECT_DOUBLE_EQ(50, theLocation.getLocationWeight());
}
