#include "ReligionMapper/ReligionDefinitionLoader/ReligionDefinitionEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_ReligionDefinitionEntryTests, DefaultsDefaultToDefaults)
{
	std::stringstream input;
	const mappers::ReligionDefinitionEntry entry(input, "Religion catholic");

	EXPECT_TRUE(entry.getReligionDef().name.empty());
	EXPECT_TRUE(entry.getReligionDef().texture.empty());
	EXPECT_TRUE(entry.getReligionDef().heritage.empty());
	EXPECT_FALSE(entry.getReligionDef().color);
	EXPECT_TRUE(entry.getReligionDef().taboos.empty());
}

TEST(Mappers_ReligionDefinitionEntryTests, EntryCanBeLoaded)
{
	std::stringstream input;
	input << "icon = \"gfx/interface/icons/religion_icons/shiite.dds\"\n";
	input << "heritage = heritage_islamic\n";
	input << "color = { 0.4 0.7 0.3 }\n";
	input << "taboos = {\n";
	input << "	liquor wine\n";
	input << "}";
	const mappers::ReligionDefinitionEntry entry(input, "Religion catholic");

	EXPECT_TRUE(entry.getReligionDef().name.empty());
	EXPECT_EQ("gfx/interface/icons/religion_icons/shiite.dds", entry.getReligionDef().texture);
	EXPECT_EQ("heritage_islamic", entry.getReligionDef().heritage);
	EXPECT_EQ(commonItems::Color(std::array{102, 179, 77}), *entry.getReligionDef().color);
	EXPECT_THAT(entry.getReligionDef().taboos, testing::UnorderedElementsAre("liquor", "wine"));
}

TEST(Mappers_ReligionDefinitionEntryTests, BrokenColorIsNoColor)
{
	std::stringstream input;
	input << "color = { 1 }\n";
	input << "heritage = heritage_islamic\n";
	const mappers::ReligionDefinitionEntry entry(input, "Religion catholic");

	EXPECT_EQ("heritage_islamic", entry.getReligionDef().heritage);
}

TEST(Mappers_ReligionDefinitionEntryTests, BrokenColorIsReportedAndLeftUnset)
{
	std::stringstream input("color = rgb { 255 0 }\nheritage = testheritage\n");

	const std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const mappers::ReligionDefinitionEntry entry(input, "Religion catholic");
	std::cout.rdbuf(coutBuffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion catholic color is broken: Color has wrong number of components"));
	EXPECT_FALSE(entry.getReligionDef().color);
	EXPECT_EQ("testheritage", entry.getReligionDef().heritage);
}
