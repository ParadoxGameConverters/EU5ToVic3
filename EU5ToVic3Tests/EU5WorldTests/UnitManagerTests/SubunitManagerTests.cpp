#include "UnitManager/SubunitManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_SubunitManagerTests, RegimentsAndShipsAreReadWithOwnerHomeTypeAndStrength)
{
	std::stringstream input;
	input << "database = {\n";
	input << "\t1 = { owner = 3 home = 15806 type = a_musketeers strength = 0.9 }\n";
	input << "\t2 = { owner = 3 home = 15806 type = a_pikemen levies = { pop = 123 } }\n";
	input << "\t3 = { owner = 7 home = 200 type = a_landsknechts }\n";
	input << "\t4 = { owner = 7 home = 201 type = n_galleon }\n";
	input << "}\n";
	EU5::SubunitManager manager;
	manager.loadSubunits(input);

	ASSERT_EQ(4, manager.getSubunits().size());
	const auto& musketeers = manager.getSubunits().at(1);
	EXPECT_EQ(3, musketeers->getOwnerID());
	EXPECT_EQ(15806, musketeers->getHomeID());
	EXPECT_EQ("a_musketeers", musketeers->getType());
	EXPECT_FALSE(musketeers->isLevy());
	EXPECT_DOUBLE_EQ(0.9, musketeers->getStrength());

	EXPECT_TRUE(manager.getSubunits().at(2)->isLevy());
	EXPECT_DOUBLE_EQ(1.0, manager.getSubunits().at(2)->getStrength()); // not written
	EXPECT_EQ("n_galleon", manager.getSubunits().at(4)->getType());
}

TEST(EU5World_SubunitManagerTests, LeftoversAndOwnerlessSubunitsAreDropped)
{
	std::stringstream input;
	input << "database = {\n";
	input << "\t1 = none\n";											// sunk
	input << "\t2 = { home = 15806 type = a_musketeers }\n"; // nobody's
	input << "\t3 = { owner = 3 home = 15806 }\n";				// nothing
	input << "\t4 = { owner = 3 type = a_musketeers }\n";		// homeless is fine
	input << "}\n";
	EU5::SubunitManager manager;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	manager.loadSubunits(input);
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(1, manager.getSubunits().size());
	EXPECT_FALSE(manager.getSubunits().at(4)->getHomeID());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Subunit 2 has no type or owner. Dropping it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Subunit 3 has no type or owner. Dropping it."));
}
