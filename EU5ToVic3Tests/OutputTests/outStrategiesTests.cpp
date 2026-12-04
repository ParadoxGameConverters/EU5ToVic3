#include "Output/outSecretGoals/outSecretGoals.h"
#include "Output/outStrategies/outStrategies.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"

TEST(Output_OutStrategiesTests, StrategiesAreGuardedAndRandomizedWhenThereAreSeveral)
{
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->setAdmStrategies({{"ai_strategy_placate_population", 25}, {"ai_strategy_resource_expansion", 10}});
	swe->setPolStrategies({{"ai_strategy_reactionary_agenda", 0}});
	auto nobody = std::make_shared<V3::Country>();
	nobody->setTag("NOB");

	std::stringstream output;
	OUT::outStrategies(output, {{"SWE", swe}, {"NOB", nobody}});

	std::stringstream expected;
	expected << "AI = {\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\trandom_list = {\n";
	expected << "\t\t\t25 = { set_strategy = ai_strategy_placate_population }\n";
	expected << "\t\t\t10 = { set_strategy = ai_strategy_resource_expansion }\n";
	expected << "\t\t}\n";
	expected << "\t\tset_strategy = ai_strategy_reactionary_agenda\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutStrategiesTests, SecretGoalsCheckBothSidesExist)
{
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->addGoal("DAN", "antagonize");

	std::stringstream output;
	OUT::outSecretGoals(output, {{"SWE", swe}});

	std::stringstream expected;
	expected << "AI = {\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\tif = {\n";
	expected << "\t\t\tlimit = { exists = c:DAN }\n";
	expected << "\t\t\tset_secret_goal = {\n";
	expected << "\t\t\t\tcountry = c:DAN\n";
	expected << "\t\t\t\tsecret_goal = antagonize\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}
