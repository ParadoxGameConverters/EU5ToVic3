#include "ClayManager/State/SubState.h"
#include "CommonFunctions.h"
#include "Output/outCountries/outCountries.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <filesystem>
#include <fstream>
#include <gmock/gmock-matchers.h>

namespace
{
V3::Country prepCountry()
{
	V3::Country country;
	country.setTag("SWE");
	V3::ProcessedData data;
	data.color = commonItems::Color(std::array{1, 2, 3});
	data.primaryUnitColor = commonItems::Color(std::array{4, 5, 6});
	data.secondaryUnitColor = commonItems::Color(std::array{7, 8, 9});
	data.tertiaryUnitColor = commonItems::Color(std::array{10, 11, 12});
	data.type = "recognized";
	data.tier = "kingdom";
	data.cultures = {"swedish", "finnish"};
	data.religion = "protestant";
	data.capitalStateName = "STATE_SVEALAND";
	data.effects = {"effect_starting_politics_traditional"};
	data.laws = {"law_monarchy"};
	data.wealthEffect = "effect_starting_pop_wealth_low";
	country.setProcessedData(data);
	return country;
}
} // namespace

TEST(Output_OutCountriesTests, CountryDefinitionIsWritten)
{
	std::stringstream output;
	OUT::outCommonCountry(output, prepCountry());

	std::stringstream expected;
	expected << "REPLACE_OR_CREATE:SWE ?= {\n";
	expected << "\tcolor = { 1 2 3 }\n";
	expected << "\tprimary_unit_color = { 4 5 6 }\n";
	expected << "\tsecondary_unit_color = { 7 8 9 }\n"; // EU4ToVic3 wrote the map color here.
	expected << "\ttertiary_unit_color = { 10 11 12 }\n";
	expected << "\tcountry_type = recognized\n";
	expected << "\ttier = kingdom\n";
	expected << "\tcultures = { finnish swedish }\n";
	expected << "\treligion = protestant\n";
	expected << "\tcapital = STATE_SVEALAND\n";
	expected << "}\n\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCountriesTests, BlankCountryDefinitionWritesOnlyItsTag)
{
	V3::Country country;
	country.setTag("X00");

	std::stringstream output;
	OUT::outCommonCountry(output, country);

	EXPECT_EQ("REPLACE_OR_CREATE:X00 ?= {\n}\n\n", output.str());
}

TEST(Output_OutCountriesTests, CountryHistoryIsGuardedAndWritten)
{
	std::stringstream output;
	OUT::outHistoryCountry(output, prepCountry());

	std::stringstream expected;
	expected << "\tc:SWE ?= {\n";
	expected << "\t\teffect_starting_politics_traditional = yes\n";
	expected << "\t\tactivate_law = law_type:law_monarchy\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCountriesTests, PopulationHistoryIsGuardedAndWritten)
{
	std::stringstream output;
	OUT::outHistoryPopulation(output, prepCountry());

	EXPECT_EQ("\tc:SWE ?= {\n\t\teffect_starting_pop_wealth_low = yes\n\t}\n", output.str());
}

TEST(Output_OutCountriesTests, SocialHierarchyIsWrittenIntoTheDefinition)
{
	V3::Country country;
	country.setTag("BNG");
	V3::ProcessedData data;
	data.socialHierarchy = "british_indian_caste_system";
	country.setProcessedData(data);

	std::stringstream output;
	OUT::outCommonCountry(output, country);

	EXPECT_EQ("REPLACE_OR_CREATE:BNG ?= {\n\tsocial_hierarchy = british_indian_caste_system\n}\n\n", output.str());
}

TEST(Output_OutCountriesTests, RulingInterestGroupsAndInstitutionsAreWritten)
{
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.ideaEffect.rulingInterestGroups = {"ig_landowners", "ig_devout"};
	data.institutions = {{"institution_schools", 1}};
	country.setProcessedData(data);

	std::stringstream output;
	OUT::outHistoryCountry(output, country);

	std::stringstream expected;
	expected << "\tc:SWE ?= {\n";
	expected << "\t\teffect_starting_politics_traditional = yes\n";
	expected << "\t\tactivate_law = law_type:law_monarchy\n";
	expected << "\t\tset_ruling_interest_groups = {\n\t\t\tig_devout ig_landowners \n\t\t}\n";
	expected << "\t\tset_institution_investment_level = {\n\t\t\tinstitution = institution_schools\n\t\t\tlevel = 1\n\t\t}\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCountriesTests, IGIdeologiesAreAlteredInGuardedIGs)
{
	V3::Country country;
	country.setTag("CHI");
	mappers::IGIdeologyMod mod;
	mod.addedIdeologies = {"ideology_scholar_paternalistic"};
	mod.removedIdeologies = {"ideology_paternalistic"};
	country.setIGIdeologyModifiers({{"ig_landowners", mod}, {"ig_devout", mappers::IGIdeologyMod()}});

	std::stringstream output;
	OUT::outHistoryCountry(output, country);

	std::stringstream expected;
	expected << "\tc:CHI ?= {\n";
	expected << "\t\tig:ig_landowners ?= {\n";
	expected << "\t\t\tremove_ideology = ideology_paternalistic\n";
	expected << "\t\t\tadd_ideology = ideology_scholar_paternalistic\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCountriesTests, PrestigeComesAsADecayingModifierOfItsSign)
{
	V3::Country glorious;
	glorious.setTag("FRA");
	glorious.setPrestige(42.5);
	V3::Country shamed;
	shamed.setTag("BYZ");
	shamed.setPrestige(-10);
	V3::Country plain;
	plain.setTag("SWE");

	std::stringstream gloriousOutput;
	OUT::outHistoryCountry(gloriousOutput, glorious);
	std::stringstream shamedOutput;
	OUT::outHistoryCountry(shamedOutput, shamed);
	std::stringstream plainOutput;
	OUT::outHistoryCountry(plainOutput, plain);

	std::stringstream expected;
	expected << "\tc:FRA ?= {\n";
	expected << "\t\tadd_modifier = {\n";
	expected << "\t\t\tname = converted_eu5_prestige_positive\n";
	expected << "\t\t\tdays = normal_modifier_time\n";
	expected << "\t\t\tis_decaying = yes\n";
	expected << "\t\t\tmultiplier = 42.5\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), gloriousOutput.str());
	EXPECT_THAT(shamedOutput.str(), testing::HasSubstr("name = converted_eu5_prestige_negative\n"));
	EXPECT_THAT(shamedOutput.str(), testing::HasSubstr("multiplier = 10\n"));
	EXPECT_EQ("\tc:SWE ?= {\n\t}\n", plainOutput.str());
}

TEST(Output_OutCountriesTests, TreasuryIsYearsOfIncome)
{
	V3::Country country;
	country.setTag("SWE");
	country.setTreasuryYears(-0.25);

	std::stringstream output;
	OUT::outHistoryTreasury(output, country);

	EXPECT_EQ("\tc:SWE ?= {\n\t\tadd_treasury = {\n\t\t\tvalue = yearly_gross_income\n\t\t\tmultiply = -0.25\n\t\t}\n\t}\n", output.str());
}

TEST(Output_OutCountriesTests, OnlyCountriesWithStatesGetTheirTreasury)
{
	// Landless releasables have no history to add money to, and a treasury of zero years is no treasury.
	const auto onMap = std::make_shared<V3::Country>();
	onMap->setTag("GEN");
	onMap->setTreasuryYears(0.5);
	onMap->addSubState(std::make_shared<V3::SubState>());
	const auto landless = std::make_shared<V3::Country>();
	landless->setTag("FUG");
	landless->setTreasuryYears(1);
	const auto broke = std::make_shared<V3::Country>();
	broke->setTag("SWE");
	broke->addSubState(std::make_shared<V3::SubState>());

	OUT::exportHistoryTreasuries("treasuryTest", {{"GEN", onMap}, {"FUG", landless}, {"SWE", broke}});

	std::ifstream file("output/treasuryTest/common/history/global/99_converted_treasuries.txt");
	std::stringstream contents;
	contents << file.rdbuf();
	file.close();
	std::filesystem::remove_all("output/treasuryTest");

	std::stringstream expected;
	expected << commonItems::utf8BOM << "GLOBAL = {\n";
	expected << "\tc:GEN ?= {\n\t\tadd_treasury = {\n\t\t\tvalue = yearly_gross_income\n\t\t\tmultiply = 0.5\n\t\t}\n\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), contents.str());
}

TEST(Output_OutCountriesTests, StartingLiteracyIsWrittenWithoutWealth)
{
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.literacyEffect = "effect_starting_pop_literacy_high";
	data.wealthEffect = "effect_starting_pop_wealth_low";
	country.setProcessedData(data);

	std::stringstream output;
	OUT::outStartingLiteracy(output, country);

	EXPECT_EQ("\t\tc:SWE ?= { effect_starting_pop_literacy_high = yes }\n", output.str());
}

TEST(Output_OutCountriesTests, CountriesWithoutLiteracyGetNoStartingLiteracy)
{
	std::stringstream output;
	OUT::outStartingLiteracy(output, prepCountry());

	EXPECT_TRUE(output.str().empty());
}

TEST(Output_OutCountriesTests, StartingLiteracyIsSetOnGameStartForLandlessCountriesToo)
{
	V3::ProcessedData data;
	data.literacyEffect = "effect_starting_pop_literacy_low";
	const auto onMap = std::make_shared<V3::Country>();
	onMap->setTag("GEN");
	onMap->setProcessedData(data);
	onMap->addSubState(std::make_shared<V3::SubState>());
	const auto landless = std::make_shared<V3::Country>();
	landless->setTag("FUG");
	landless->setProcessedData(data);

	OUT::exportStartingLiteracies("literacyTest", {{"GEN", onMap}, {"FUG", landless}});

	std::ifstream file("output/literacyTest/common/on_actions/99_converted_literacy.txt");
	std::stringstream contents;
	contents << file.rdbuf();
	file.close();
	std::filesystem::remove_all("output/literacyTest");

	std::stringstream expected;
	expected << commonItems::utf8BOM << "on_game_started_after_lobby = {\n\ton_actions = { converter_set_starting_literacy }\n}\n\n";
	expected << "converter_set_starting_literacy = {\n\teffect = {\n";
	expected << "\t\tc:FUG ?= { effect_starting_pop_literacy_low = yes }\n";
	expected << "\t\tc:GEN ?= { effect_starting_pop_literacy_low = yes }\n";
	expected << "\t}\n}\n";
	EXPECT_EQ(expected.str(), contents.str());
}

TEST(Output_OutCountriesTests, ReleasableIsWrittenWithItsProvinces)
{
	V3::Country country;
	country.setTag("DED");
	country.addUnownedProvinces({"x000003", "x000004"});

	std::stringstream output;
	OUT::outReleasableCountry(output, country);

	std::stringstream expected;
	expected << "REPLACE_OR_CREATE:DED ?= {\n";
	expected << "\tprovinces = { x000003 x000004 }\n";
	expected << "\tai_will_do = { always = no }\n";
	expected << "}\n\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCountriesTests, MajorFormablesComeOutWithTheirNewLandAndCultures)
{
	std::stringstream input;
	input << "geographic_region = geographic_region_greater_germany\n";
	input << "is_major_formation = yes\n";
	input << "required_states_fraction = 0.73\n";
	input << "possible = { OR = { country_has_primary_culture = cu:north_german country_has_primary_culture = cu:south_german } }\n";
	V3::MajorFormablesEntry altered(input);
	altered.setStates({"STATE_A", "STATE_B"});
	altered.addCulture("frankish");
	std::stringstream input2("use_culture_states = yes is_major_formation = yes");
	const V3::MajorFormablesEntry untouched(input2);

	std::stringstream output;
	OUT::outMajorFormable(output, "GER", altered);
	OUT::outMajorFormable(output, "ITA", untouched);

	EXPECT_THAT(output.str(), testing::HasSubstr("GER = {\n\tstates = { STATE_A STATE_B }\n\tis_major_formation = yes\n\trequired_states_fraction = 0.73\n"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("geographic_region")));
	EXPECT_THAT(output.str(), testing::HasSubstr("cu:frankish"));
	EXPECT_THAT(output.str(), testing::HasSubstr("ITA = {\n\tuse_culture_states = yes\n\tis_major_formation = yes\n}\n"));
}

TEST(Output_OutCountriesTests, RenamedColoniesGetADecisionToTakeUpTheirColonialTagOnceFree)
{
	// The player named their colony Nueva Dalmacia, and it stayed Nueva Dalmacia (X00) under its overlord. Peru (PEU) waits for it.
	std::stringstream output;
	OUT::outColonialRenameDecision(output, "X00", "PEU");

	std::stringstream expected;
	expected << "converted_X00_becomes_PEU_decision = {\n";
	expected << "\tis_shown = {\n";
	expected << "\t\texists = c:X00\n";
	expected << "\t\tc:X00 ?= THIS\n";
	expected << "\t\tNOT = { exists = c:PEU }\n"; // hidden for good once someone else is Peru.
	expected << "\t}\n";
	expected << "\tpossible = {\n";
	expected << "\t\tis_subject = no\n";
	expected << "\t}\n";
	expected << "\twhen_taken = {\n";
	expected << "\t\tchange_tag = PEU\n";
	expected << "\t}\n";
	expected << "\tai_chance = {\n";
	expected << "\t\tvalue = 1\n"; // the AI takes it too.
	expected << "\t}\n";
	expected << "}\n\n";
	EXPECT_EQ(expected.str(), output.str());
}
