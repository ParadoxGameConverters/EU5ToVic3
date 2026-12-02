#include "ProvinceManager/ProvinceManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_ProvinceManagerTests, defaultProvinceManagerIsEmpty)
{
	EU5::ProvinceManager theProvinceManager;

	EXPECT_TRUE(theProvinceManager.getSeenLocations().empty());
}

TEST(EU5World_ProvinceManagerTests, LocationsCanBeRegistered)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(2, "b");

	EXPECT_TRUE(theProvinceManager.getSeenLocations().contains("a"));
	EXPECT_TRUE(theProvinceManager.getSeenLocations().contains("b"));
}

TEST(EU5World_ProvinceManagerTests, accessingNonExistentLocationReturnsNullptr)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(2, "b");

	auto location = theProvinceManager.getSeenLocationByID(42);
	EXPECT_EQ(nullptr, location);
}

TEST(EU5World_ProvinceManagerTests, SameNamedLocationsCanNotBeRegistered)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(2, "a");

	EXPECT_TRUE(theProvinceManager.getSeenLocations().contains("a"));
	EXPECT_EQ(1, theProvinceManager.getSeenLocationByID(1)->getID());

	auto two = theProvinceManager.getSeenLocationByID(2);
	EXPECT_EQ(nullptr, two);
}

TEST(EU5World_ProvinceManagerTests, duplicateIDIsIgnored)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(1, "b"); // Same ID, different name. Garbage.

	EXPECT_TRUE(theProvinceManager.getSeenLocations().contains("a"));
	EXPECT_FALSE(theProvinceManager.getSeenLocations().contains("b"));
	EXPECT_EQ("a", theProvinceManager.getSeenLocationByID(1)->getName());
}

TEST(EU5World_ProvinceManagerTests, LocationsCanBeRetrieved)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(2, "b");

	EXPECT_EQ(1, theProvinceManager.getSeenLocationByID(1)->getID());
	EXPECT_EQ(2, theProvinceManager.getSeenLocationByID(2)->getID());
}

TEST(EU5World_ProvinceManagerTests, LocationsCanBeParsed)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");
	theProvinceManager.registerLocation(2, "b");

	std::stringstream input;
	input << "locations={\n";
	input << "1 = { owner = 4 }\n";
	input << "2 = { controller = 5 }\n";
	input << "}\n";
	theProvinceManager.loadProvinces(input);

	EXPECT_EQ(4, theProvinceManager.getAllLocations().at("a")->getOwnerID());
	EXPECT_EQ(5, theProvinceManager.getAllLocations().at("b")->getControllerID());
}

TEST(EU5World_ProvinceManagerTests, UnregisteredLocationsCannotBeParsed)
{
	EU5::ProvinceManager theProvinceManager;
	std::stringstream input;
	input << "locations={\n";
	input << "1 = { owner = 4 }\n";
	input << "2 = { controller = 5 }\n";
	input << "}\n";
	theProvinceManager.loadProvinces(input);

	EXPECT_TRUE(theProvinceManager.getAllLocations().empty());
}

TEST(EU5World_ProvinceManagerTests, insaneLocationIDsAreIgnored)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "a");

	std::stringstream input;
	input << "locations={\n";
	input << "99999999999999999999 = { owner = 4 }\n"; // Doesn't fit in an int. Must not throw.
	input << "1 = { owner = 4 }\n";
	input << "}\n";
	theProvinceManager.loadProvinces(input);

	ASSERT_EQ(1, theProvinceManager.getAllLocations().size());
	EXPECT_EQ(4, theProvinceManager.getAllLocations().at("a")->getOwnerID());
}
