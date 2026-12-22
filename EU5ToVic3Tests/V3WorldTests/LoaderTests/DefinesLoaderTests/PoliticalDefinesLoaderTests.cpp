#include "Loaders/DefinesLoader/PoliticalDefinesLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_PoliticalDefinesLoaderTests, DefaultsAreTheOldConstants)
{
	const V3::PoliticalDefinesLoader defines;

	EXPECT_DOUBLE_EQ(0.1, defines.getLeadingPackShare());
	EXPECT_DOUBLE_EQ(0.15, defines.getLiterateCountry());
	EXPECT_EQ("institution_schools", defines.getSchoolsInstitution());
	EXPECT_EQ(5, defines.getTreatyBindingYears());
	EXPECT_EQ(50, defines.getDefaultLibertyDesire());
	EXPECT_DOUBLE_EQ(0.6, defines.getReleasableStateShare());
	EXPECT_EQ("geographic_region_old_world", defines.getOldWorldRegion());
	EXPECT_TRUE(defines.getFranchiseLaws().contains("law_universal_suffrage"));
	EXPECT_TRUE(defines.getElectingParliamentCultures().contains("yankee"));
}

TEST(V3World_PoliticalDefinesLoaderTests, DefinesCanBeLoaded)
{
	std::stringstream input;
	input << "leading_pack_share = 0.2\n";
	input << "literate_country = 0.3\n";
	input << "schools_institution = institution_academies\n";
	input << "treaty_binding_years = 10\n";
	input << "default_liberty_desire = 40\n";
	input << "releasable_state_share = 0.5\n";
	input << "old_world_region = geographic_region_europe\n";
	input << "franchise_laws = { law_census_voting }\n";
	input << "electing_parliament_cultures = { boer }\n";
	V3::PoliticalDefinesLoader defines;
	defines.loadPoliticalDefines(input);

	EXPECT_DOUBLE_EQ(0.2, defines.getLeadingPackShare());
	EXPECT_DOUBLE_EQ(0.3, defines.getLiterateCountry());
	EXPECT_EQ("institution_academies", defines.getSchoolsInstitution());
	EXPECT_EQ(10, defines.getTreatyBindingYears());
	EXPECT_EQ(40, defines.getDefaultLibertyDesire());
	EXPECT_DOUBLE_EQ(0.5, defines.getReleasableStateShare());
	EXPECT_EQ("geographic_region_europe", defines.getOldWorldRegion());
	EXPECT_THAT(defines.getFranchiseLaws(), testing::ElementsAre("law_census_voting"));
	EXPECT_THAT(defines.getElectingParliamentCultures(), testing::ElementsAre("boer"));
}
