#include "CountrySetupLoader/CountrySetup.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CountrySetupTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::CountrySetup setup(input, commonItems::Color::Factory(), "Country FRA");

	EXPECT_FALSE(setup.getColor());
	EXPECT_FALSE(setup.getSecondaryColor());
	EXPECT_TRUE(setup.getCulture().empty());
	EXPECT_TRUE(setup.getReligion().empty());
}

TEST(EU5World_CountrySetupTests, setupCanBeLoaded)
{
	std::stringstream input;
	input << "color = map_FRA\n";
	input << "color2 = rgb { 16 41 202 }\n";
	input << "unit_color0 = rgb { 0 38 94 }\n";
	input << "culture_definition = french\n";
	input << "religion_definition = catholic\n";
	input << "description_category = military\n";
	input << "difficulty = 3\n";
	commonItems::Color::Factory colorFactory;
	colorFactory.addNamedColor("map_FRA", commonItems::Color(std::array{20, 50, 210}));
	const EU5::CountrySetup setup(input, colorFactory, "Country FRA");

	ASSERT_TRUE(setup.getColor());
	EXPECT_EQ("= rgb { 20 50 210 }", setup.getColor()->outputRgb());
	ASSERT_TRUE(setup.getSecondaryColor());
	EXPECT_EQ("= rgb { 16 41 202 }", setup.getSecondaryColor()->outputRgb());
	EXPECT_EQ("french", setup.getCulture());
	EXPECT_EQ("catholic", setup.getReligion());
}

TEST(EU5World_CountrySetupTests, brokenColorsAreDroppedWithWarnings)
{
	std::stringstream input;
	input << "color = map_nonexistent\n";
	input << "color2 = rgb { 16 41 }\n";
	input << "culture_definition = french\n";

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const EU5::CountrySetup setup(input, commonItems::Color::Factory(), "Country FRA");
	std::cout.rdbuf(coutBuffer);

	EXPECT_FALSE(setup.getColor());
	EXPECT_FALSE(setup.getSecondaryColor());
	EXPECT_EQ("french", setup.getCulture());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country FRA color is broken: map_nonexistent was not a cached color"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country FRA secondary color is broken: Color has wrong number of components"));
}

TEST(EU5World_CountrySetupTests, outOfRangeColorsAreClampedQuietly)
{
	std::stringstream input;
	input << "color = rgb { 261 66 63 }\n"; // Vanilla SYZ. Players can't do anything about it.
	input << "color2 = rgb\n";
	input << "\t{ 300 -5 7 }\n"; // brace on its own line, as in melted saves
	input << "culture_definition = french\n";

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const EU5::CountrySetup setup(input, commonItems::Color::Factory(), "Country FRA");
	std::cout.rdbuf(coutBuffer);

	ASSERT_TRUE(setup.getColor());
	EXPECT_EQ("= rgb { 255 66 63 }", setup.getColor()->outputRgb());
	ASSERT_TRUE(setup.getSecondaryColor());
	EXPECT_EQ("= rgb { 255 0 7 }", setup.getSecondaryColor()->outputRgb());
	EXPECT_EQ("french", setup.getCulture());
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("Clamping")));
}
