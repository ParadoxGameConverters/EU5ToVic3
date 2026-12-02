#include "ReligionLoader/ReligionEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::UnorderedElementsAre;

TEST(EU5World_ReligionEntryTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::ReligionEntry entry(input, commonItems::Color::Factory());

	EXPECT_TRUE(entry.getGroup().empty());
	EXPECT_FALSE(entry.getColor());
	EXPECT_TRUE(entry.getTags().empty());
	EXPECT_TRUE(entry.getLanguage().empty());
}

TEST(EU5World_ReligionEntryTests, entryCanBeLoaded)
{
	std::stringstream input;
	input << "color = religion_catholic\n";
	input << "group = christian\n";
	input << "language = church_slavonic_language\n";
	input << "enable = 9999.1.1\n";
	input << "religious_aspects = 3\n";
	input << "definition_modifier = { global_max_literacy = 5 }\n";
	input << "opinions = { calvinist = positive }\n";
	input << "unique_names = { name_aaron Ezra }\n";
	input << "tags = { protestant_gfx christian_gfx }\n";
	input << "custom_tags = { protestant church_aspects }\n";
	commonItems::Color::Factory colorFactory;
	colorFactory.addNamedColor("religion_catholic", commonItems::Color(std::array{204, 204, 0}));
	const EU5::ReligionEntry entry(input, colorFactory);

	EXPECT_EQ("christian", entry.getGroup());
	ASSERT_TRUE(entry.getColor());
	EXPECT_EQ("= rgb { 204 204 0 }", entry.getColor()->outputRgb());
	EXPECT_EQ("church_slavonic_language", entry.getLanguage());
	EXPECT_THAT(entry.getTags(), UnorderedElementsAre("protestant_gfx", "christian_gfx"));
}

TEST(EU5World_ReligionEntryTests, brokenColorIsDroppedWithWarning)
{
	std::stringstream input;
	input << "color = religion_nonexistent\n";
	input << "group = christian\n";

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const EU5::ReligionEntry entry(input, commonItems::Color::Factory());
	std::cout.rdbuf(coutBuffer);

	EXPECT_FALSE(entry.getColor());
	EXPECT_EQ("christian", entry.getGroup());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion color is broken: religion_nonexistent was not a cached color"));
}
