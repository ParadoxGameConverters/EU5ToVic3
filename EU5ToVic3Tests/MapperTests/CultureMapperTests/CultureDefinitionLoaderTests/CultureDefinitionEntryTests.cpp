#include "CultureMapper/CultureDefinitionLoader/CultureDefinitionEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CultureDefinitionEntryTests, DefaultsDefaultToDefaults)
{
	std::stringstream input;
	const mappers::CultureDefinitionEntry entry(input, "Culture french");

	EXPECT_TRUE(entry.getCultureDef().name.empty());
	EXPECT_FALSE(entry.getCultureDef().color);
	EXPECT_FALSE(entry.getCultureDef().religion);
	EXPECT_FALSE(entry.getCultureDef().language);
	EXPECT_FALSE(entry.getCultureDef().heritage);
	EXPECT_TRUE(entry.getCultureDef().traditions.empty());
	EXPECT_TRUE(entry.getCultureDef().obsessions.empty());
	EXPECT_TRUE(entry.getCultureDef().taboos.empty());
	EXPECT_TRUE(entry.getCultureDef().maleCommonFirstNames.empty());
	EXPECT_TRUE(entry.getCultureDef().femaleCommonFirstNames.empty());
	EXPECT_TRUE(entry.getCultureDef().nobleLastNames.empty());
	EXPECT_TRUE(entry.getCultureDef().commonLastNames.empty());
	EXPECT_TRUE(entry.getCultureDef().maleRegalFirstNames.empty());
	EXPECT_TRUE(entry.getCultureDef().femaleRegalFirstNames.empty());
	EXPECT_TRUE(entry.getCultureDef().regalLastNames.empty());
	EXPECT_TRUE(entry.getCultureDef().ethnicities.empty());
	EXPECT_FALSE(entry.getCultureDef().graphics);
	EXPECT_FALSE(entry.getCultureDef().skipExport);
}

TEST(Mappers_CultureDefinitionEntryTests, EntryCanBeLoaded)
{
	std::stringstream input;
	input << "color = rgb{ 1 2 3 }\n";
	input << "religion = religion_1\n";
	input << "heritage = testheritage\n";
	input << "language = testlanguage\n";
	input << "traditions = { testtrait1 }\n";
	input << "obsessions = { obsession_1 }\n";
	input << "taboos = { taboo_1 taboo_2 }\n";
	input << "male_common_first_names= { mcfn1 mcfn2 }\n";
	input << "female_common_first_names = { fcfn1 fcfn2 }\n";
	input << "noble_last_names = { nln1 nln2 }\n";
	input << "common_last_names={ cln1 cln2 }\n";
	input << "male_regal_first_names = { mrfn1 mrfn2 }\n";
	input << "female_regal_first_names = { frfn1 frfn2 }\n";
	input << "regal_last_names = { rln1 rln2 }\n";
	input << "ethnicities = {\n";
	input << "	1 = ethnotest\n";
	input << "}\n";
	input << "graphics = graphtest\n";
	const mappers::CultureDefinitionEntry entry(input, "Culture french");

	EXPECT_TRUE(entry.getCultureDef().name.empty());
	EXPECT_EQ(commonItems::Color(std::array{1, 2, 3}), *entry.getCultureDef().color);
	EXPECT_EQ("religion_1", entry.getCultureDef().religion);
	EXPECT_EQ("testheritage", entry.getCultureDef().heritage);
	EXPECT_EQ("testlanguage", entry.getCultureDef().language);
	EXPECT_THAT(entry.getCultureDef().traditions, testing::UnorderedElementsAre("testtrait1"));
	EXPECT_THAT(entry.getCultureDef().obsessions, testing::UnorderedElementsAre("obsession_1"));
	EXPECT_THAT(entry.getCultureDef().taboos, testing::UnorderedElementsAre("taboo_1", "taboo_2"));
	EXPECT_THAT(entry.getCultureDef().maleCommonFirstNames, testing::UnorderedElementsAre("mcfn1", "mcfn2"));
	EXPECT_THAT(entry.getCultureDef().femaleCommonFirstNames, testing::UnorderedElementsAre("fcfn1", "fcfn2"));
	EXPECT_THAT(entry.getCultureDef().nobleLastNames, testing::UnorderedElementsAre("nln1", "nln2"));
	EXPECT_THAT(entry.getCultureDef().commonLastNames, testing::UnorderedElementsAre("cln1", "cln2"));
	EXPECT_THAT(entry.getCultureDef().maleRegalFirstNames, testing::UnorderedElementsAre("mrfn1", "mrfn2"));
	EXPECT_THAT(entry.getCultureDef().femaleRegalFirstNames, testing::UnorderedElementsAre("frfn1", "frfn2"));
	EXPECT_THAT(entry.getCultureDef().regalLastNames, testing::UnorderedElementsAre("rln1", "rln2"));
	EXPECT_THAT(entry.getCultureDef().ethnicities, testing::UnorderedElementsAre("ethnotest"));
	EXPECT_EQ("graphtest", entry.getCultureDef().graphics);
	EXPECT_TRUE(entry.getCultureDef().nameLocBlock.empty()); // names are loc keys the game has
}

TEST(Mappers_CultureDefinitionEntryTests, BrokenColorIsReportedAndLeftUnset)
{
	std::stringstream input("color = rgb { 255 0 }\nheritage = testheritage\n");

	const std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const mappers::CultureDefinitionEntry entry(input, "Culture french");
	std::cout.rdbuf(coutBuffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture french color is broken: Color has wrong number of components"));
	EXPECT_FALSE(entry.getCultureDef().color);
	EXPECT_EQ("testheritage", entry.getCultureDef().heritage);
}
