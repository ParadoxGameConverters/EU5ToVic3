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
	EXPECT_FALSE(theLocation.getOwnerID());
	EXPECT_FALSE(theLocation.getControllerID());
	EXPECT_EQ(0, theLocation.getDevelopment());
	EXPECT_EQ(0, theLocation.getControl());
	EXPECT_TRUE(theLocation.getLanguage().empty());
	EXPECT_TRUE(theLocation.getDialect().empty());
	EXPECT_TRUE(theLocation.getRank().empty());
	EXPECT_TRUE(theLocation.getRawMaterial().empty());
	EXPECT_TRUE(theLocation.getCoreIDs().empty());
	EXPECT_FALSE(theLocation.getCultureID());
	EXPECT_FALSE(theLocation.getReligionID());
	EXPECT_TRUE(theLocation.getPopIDs().empty());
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

	EXPECT_EQ(1, *theLocation.getOwnerID());
	EXPECT_EQ(2, *theLocation.getControllerID());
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

TEST(EU5World_LocationTests, saveLocationCanBeParsed)
{
	// Stockholm at 1337.4.1, trimmed.
	EU5::Location theLocation(1, "stockholm");
	std::stringstream input;
	input << "owner=3\n";
	input << "controller=3\n";
	input << "previous_owner=3\n";
	input << "market=29\n";
	input << "cores={ 3 }\n";
	input << "scripted_cores={ { scripted_core_country=3 scripted_core_grant_date=1337.4.1 } }\n";
	input << "religion=12\n";
	input << "culture=1851\n";
	input << "secondary_culture=1001\n"; // not interested.
	input << "language=scandinavian_language\n";
	input << "dialect=swedish_dialect\n";
	input << "rank=town\n";
	input << "raw_material=clay\n";
	input << "development=20.75\n";
	input << "control=0.68678\n";
	input << "population={\n";
	input << "\tpop_stats={ nobles={ population_ratio=0.21861 } peasants={ unemployed=17.82652 } }\n";
	input << "\tbiggest=0\n";
	input << "\tlast_culture={ data={ { culture=1047 change=0.00026 } } }\n"; // culture in here must not leak into the location.
	input << "\tpops={ 0 1 2 3 4 52407 52408 5 6 }\n";
	input << "}\n";
	input << "integration_data={ { integration=core integration_owner=3 } }\n";
	theLocation.parseData(input);

	EXPECT_EQ(3, *theLocation.getOwnerID());
	EXPECT_EQ(3, *theLocation.getControllerID());
	EXPECT_THAT(theLocation.getCoreIDs(), UnorderedElementsAre(3));
	EXPECT_EQ(12, *theLocation.getReligionID());
	EXPECT_EQ(1851, *theLocation.getCultureID());
	EXPECT_TRUE(theLocation.getCulture().empty()); // it's an ID, the linker will name it.
	EXPECT_EQ("town", theLocation.getRank());
	EXPECT_EQ("clay", theLocation.getRawMaterial());
	EXPECT_DOUBLE_EQ(20.75, theLocation.getDevelopment());
	EXPECT_DOUBLE_EQ(0.68678, theLocation.getControl());
	EXPECT_THAT(theLocation.getPopIDs(), testing::ElementsAre(0, 1, 2, 3, 4, 52407, 52408, 5, 6));
}

TEST(EU5World_LocationTests, zeroOwnerIsARealOwner)
{
	// Country 0 is DUMMY. Unlikely to own anything, but it's not "no owner".
	EU5::Location theLocation(1, "stockholm");
	std::stringstream input;
	input << "owner=0\n";
	theLocation.parseData(input);

	ASSERT_TRUE(theLocation.getOwnerID());
	EXPECT_EQ(0, *theLocation.getOwnerID());
}

TEST(EU5World_LocationTests, garbageOwnerIsNoOwner)
{
	EU5::Location theLocation(1, "stockholm");
	std::stringstream input;
	input << "owner=none\n";
	input << "controller=\"SWE\"\n"; // tags are not IDs.
	theLocation.parseData(input);

	EXPECT_FALSE(theLocation.getOwnerID());
	EXPECT_FALSE(theLocation.getControllerID());
}

TEST(EU5World_LocationTests, namedCultureAndReligionAreTakenAsNames)
{
	// Should anyone hand us a save with names instead of IDs, we take those directly.
	EU5::Location theLocation(1, "stockholm");
	std::stringstream input;
	input << "culture=swedish\n";
	input << "religion=catholic\n";
	theLocation.parseData(input);

	EXPECT_FALSE(theLocation.getCultureID());
	EXPECT_FALSE(theLocation.getReligionID());
	EXPECT_EQ("swedish", theLocation.getCulture());
	EXPECT_EQ("catholic", theLocation.getReligion());
}

TEST(EU5World_LocationTests, buildingLevelsAddUp)
{
	EU5::Location theLocation(1, "stockholm");
	theLocation.addBuilding("brewery");
	theLocation.addBuilding("brewery", 2);
	theLocation.addBuilding("temple", 3);

	EXPECT_THAT(theLocation.getBuildings(), UnorderedElementsAre("brewery", "temple"));
	EXPECT_EQ(3, theLocation.getBuildingLevels().at("brewery"));
	EXPECT_EQ(3, theLocation.getBuildingLevels().at("temple"));
}
