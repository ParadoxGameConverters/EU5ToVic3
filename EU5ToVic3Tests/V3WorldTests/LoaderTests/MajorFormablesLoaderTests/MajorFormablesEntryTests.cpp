#include "Loaders/MajorFormablesLoader/MajorFormablesEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_MajorFormablesEntryTests, DefaultsDefaultToDefaults)
{
	const V3::MajorFormablesEntry entry;

	EXPECT_TRUE(entry.getStanzas().empty());
	EXPECT_TRUE(entry.getPossible().empty());
	EXPECT_FALSE(entry.isMajor());
	EXPECT_TRUE(entry.getGeographicRegion().empty());
	EXPECT_FALSE(entry.usesCultureStates());
	EXPECT_TRUE(entry.getStates().empty());
}

TEST(V3World_MajorFormablesEntryTests, FormableCanBeLoaded)
{
	std::stringstream input;
	input << "geographic_region = geographic_region_scandinavia\n";
	input << "is_major_formation = yes\n";
	input << "stanza2 = { something else }\n";
	input << "possible = {\n";
	input << "	OR = {\n";
	input << "		country_has_primary_culture = cu:cul1\n";
	input << "		country_has_primary_culture = cu:cul2\n";
	input << "	}\n";
	input << "}\n";
	const V3::MajorFormablesEntry entry(input);

	EXPECT_TRUE(entry.isMajor());
	EXPECT_EQ("geographic_region_scandinavia", entry.getGeographicRegion());
	ASSERT_EQ(2, entry.getStanzas().size());
	EXPECT_EQ("is_major_formation = yes", entry.getStanzas()[0]);
	EXPECT_EQ("stanza2 = { something else }", entry.getStanzas()[1]);
	EXPECT_THAT(entry.getPossible(), testing::HasSubstr("cu:cul2"));
}

TEST(V3World_MajorFormablesEntryTests, AddedCulturesJoinTheOnesPossibleAsksFor)
{
	std::stringstream input;
	input << "possible = { OR = { country_has_primary_culture = cu:cul1 country_has_primary_culture = cu:cul2 } }\n";
	V3::MajorFormablesEntry entry(input);
	entry.addCulture("cul3");

	const auto possible = entry.getAlteredPossible();

	EXPECT_THAT(possible, testing::HasSubstr("cu:cul3"));
	EXPECT_LT(possible.find("OR"), possible.find("cu:cul3")); // inside the OR, not next to it.
}

TEST(V3World_MajorFormablesEntryTests, LoneCultureRequirementsAreLeftAlone)
{
	// Adding a second culture next to a lone one would demand both.
	std::stringstream input;
	input << "possible = { country_has_primary_culture = cu:cul1 }\n";
	V3::MajorFormablesEntry entry(input);
	entry.addCulture("cul3");

	EXPECT_THAT(entry.getAlteredPossible(), testing::Not(testing::HasSubstr("cul3")));
}
