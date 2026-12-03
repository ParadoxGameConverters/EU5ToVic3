#include "Output/outCountries/outCountries.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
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
	data.populationEffects = {"effect_starting_pop_wealth_low"};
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

TEST(Output_OutCountriesTests, InterestGroupsAndInstitutionsAreWritten)
{
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.ideaEffect.rulingInterestGroups = {"ig_landowners", "ig_devout"};
	data.ideaEffect.boostedInterestGroups = {"ig_landowners"};
	data.ideaEffect.suppressedInterestGroups = {"ig_intelligentsia"};
	data.institutions = {{"institution_schools", 1}};
	country.setProcessedData(data);

	std::stringstream output;
	OUT::outHistoryCountry(output, country);

	std::stringstream expected;
	expected << "\tc:SWE ?= {\n";
	expected << "\t\teffect_starting_politics_traditional = yes\n";
	expected << "\t\tactivate_law = law_type:law_monarchy\n";
	expected << "\t\tset_ruling_interest_groups = {\n\t\t\tig_devout ig_landowners \n\t\t}\n";
	expected << "\t\tig:ig_landowners ?= {\n\t\t\tset_bolstering = yes\n\t\t}\n"; // not set_ig_bolstering, that's pre-1.15.
	expected << "\t\tig:ig_intelligentsia ?= {\n\t\t\tset_suppression = yes\n\t\t}\n";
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
