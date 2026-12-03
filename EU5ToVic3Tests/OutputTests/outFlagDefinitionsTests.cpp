#include "Output/outFlagDefinitions/outFlagDefinitions.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(Output_FlagDefinitionsTests, flagDefinitionsAreWrittenForCountriesWithFlags)
{
	const auto swe = std::make_shared<V3::Country>(); // keeps its vanilla flag, so nothing from us.
	const auto bja = std::make_shared<V3::Country>();
	bja->addFlag(V3::FlagCrafter::Default, "eu5_BJA");
	bja->addFlag(V3::FlagCrafter::Republic, "eu5_BJA_republic");
	bja->addFlag(V3::FlagCrafter::Monarchy, "eu5_BJA_monarchy");
	bja->addFlag(V3::FlagCrafter::Theocracy, "eu5_BJA_theocracy");
	bja->addFlag(V3::FlagCrafter::Communist, "eu5_BJA_crafted_communist");
	bja->addFlag(V3::FlagCrafter::Fascist, "eu5_BJA_crafted_fascist");

	std::stringstream output;
	OUT::outFlagDefinitions(output, {{"SWE", swe}, {"BJA", bja}});

	std::stringstream expected;
	expected << "BJA = {\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA\n";
	expected << "\t\tpriority = 1\n";
	expected << "\t}\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA_republic\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA_republic\n";
	expected << "\t\tpriority = 10\n";
	expected << "\t\ttrigger = { coa_def_republic_flag_trigger = yes }\n";
	expected << "\t}\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA_monarchy\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA_monarchy\n";
	expected << "\t\tpriority = 10\n";
	expected << "\t\ttrigger = { coa_def_monarchy_flag_trigger = yes }\n";
	expected << "\t}\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA_theocracy\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA_theocracy\n";
	expected << "\t\tpriority = 20\n";
	expected << "\t\ttrigger = { coa_def_theocracy_flag_trigger = yes }\n";
	expected << "\t}\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA_crafted_communist\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA_crafted_communist\n";
	expected << "\t\tpriority = 1500\n";
	expected << "\t\ttrigger = { coa_def_communist_flag_trigger = yes }\n";
	expected << "\t}\n";
	expected << "\tflag_definition = {\n";
	expected << "\t\tcoa = eu5_BJA_crafted_fascist\n";
	expected << "\t\tallow_overlord_canton = yes\n";
	expected << "\t\tsubject_canton = eu5_BJA_crafted_fascist\n";
	expected << "\t\tpriority = 1500\n";
	expected << "\t\ttrigger = { coa_def_fascist_flag_trigger = yes }\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}
