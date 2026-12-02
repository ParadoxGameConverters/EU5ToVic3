#include "DefaultMapParser/DefaultMapParser.h"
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

TEST(EU5World_ProvinceManagerTests, locationsCanBeClassifiedByDefaultMap)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "stockholm");
	theProvinceManager.registerLocation(2, "stockholms_skargard");
	theProvinceManager.registerLocation(3, "malaren");
	theProvinceManager.registerLocation(4, "s_jamtland_wasteland");
	theProvinceManager.registerLocation(5, "timimoun_qulaia_corridor");
	theProvinceManager.registerLocation(6, "uppsala");

	std::stringstream mapInput;
	mapInput << "sea_zones = { stockholms_skargard nonexistent_sea }\n"; // seas we haven't seen are of no concern.
	mapInput << "lakes = { malaren }\n";
	mapInput << "impassable_mountains = { s_jamtland_wasteland }\n";
	mapInput << "non_ownable = { timimoun_qulaia_corridor }\n";
	std::stringstream portsInput;
	portsInput << "LandProvince;SeaZone;x;y;\n";
	portsInput << "stockholm;stockholms_skargard;8532;6945;x\n";
	EU5::DefaultMapParser defaultMapParser;
	defaultMapParser.loadDefaultMap(mapInput);
	defaultMapParser.loadPorts(portsInput);

	theProvinceManager.classifyLocations(defaultMapParser);

	const auto& stockholm = theProvinceManager.getSeenLocationByID(1);
	EXPECT_TRUE(stockholm->isCoastal());
	EXPECT_FALSE(stockholm->isSea());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(2)->isSea());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(3)->isLake());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(4)->isImpassable());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(5)->isNonOwnable());

	const auto& uppsala = theProvinceManager.getSeenLocationByID(6);
	EXPECT_FALSE(uppsala->isSea());
	EXPECT_FALSE(uppsala->isLake());
	EXPECT_FALSE(uppsala->isImpassable());
	EXPECT_FALSE(uppsala->isNonOwnable());
	EXPECT_FALSE(uppsala->isCoastal());
}
