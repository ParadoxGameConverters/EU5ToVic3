#include "ClayManager/State/SubState.h"
#include "EconomyManager/Building/Building.h"
#include "Output/outBuildings/outBuildings.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<V3::State> makeState(const std::string& name, const std::vector<std::shared_ptr<V3::Building>>& buildings)
{
	const auto owner = std::make_shared<V3::Country>();
	owner->setTag("SWE");
	const auto state = std::make_shared<V3::State>();
	state->setStateName(name);
	const auto subState = std::make_shared<V3::SubState>();
	subState->setOwner(owner);
	for (const auto& building: buildings)
		subState->addBuilding(building);
	state->addSubState(subState);
	return state;
}
} // namespace

TEST(Output_OutBuildingsTests, BuildingIsWrittenWithEveryKindOfOwner)
{
	const auto factory = std::make_shared<V3::Building>();
	factory->setName("building_food_industry");
	factory->setLevel(4);
	factory->addPM("pm_bakery");
	factory->addInvestor(1, "national", "STATE_SVEALAND", "SWE");
	factory->addInvestor(2, "local", "STATE_SVEALAND", "SWE");
	factory->addInvestor(1, "building_financial_district", "STATE_LONDON", "GBR");

	std::stringstream output;
	OUT::outBuildings(output, {{"STATE_SVEALAND", makeState("STATE_SVEALAND", {factory})}});

	std::stringstream expected;
	expected << "BUILDINGS = {\n";
	expected << "\ts:STATE_SVEALAND = {\n";
	expected << "\t\tregion_state:SWE = {\n";
	expected << "\t\t\tcreate_building = {\n";
	expected << "\t\t\t\tbuilding = \"building_food_industry\"\n";
	expected << "\t\t\t\tadd_ownership = {\n";
	expected << "\t\t\t\t\tcountry = {\n";
	expected << "\t\t\t\t\t\tcountry = c:SWE\n";
	expected << "\t\t\t\t\t\tlevels = 1\n";
	expected << "\t\t\t\t\t}\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t\tadd_ownership = {\n";
	expected << "\t\t\t\t\tbuilding = {\n";
	expected << "\t\t\t\t\t\ttype = building_food_industry\n"; // its own workers
	expected << "\t\t\t\t\t\tcountry = c:SWE\n";
	expected << "\t\t\t\t\t\tlevels = 2\n";
	expected << "\t\t\t\t\t\tregion = STATE_SVEALAND\n";
	expected << "\t\t\t\t\t}\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t\tadd_ownership = {\n";
	expected << "\t\t\t\t\tbuilding = {\n";
	expected << "\t\t\t\t\t\ttype = building_financial_district\n";
	expected << "\t\t\t\t\t\tcountry = c:GBR\n";
	expected << "\t\t\t\t\t\tlevels = 1\n";
	expected << "\t\t\t\t\t\tregion = STATE_LONDON\n";
	expected << "\t\t\t\t\t}\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t\treserves = 1\n";
	expected << "\t\t\t\tactivate_production_methods = { \"pm_bakery\" }\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutBuildingsTests, StatesWithoutBuildingsAreSkipped)
{
	std::stringstream output;
	OUT::outBuildings(output, {{"STATE_SVEALAND", makeState("STATE_SVEALAND", {})}});

	EXPECT_EQ("BUILDINGS = {\n}\n", output.str());
}
