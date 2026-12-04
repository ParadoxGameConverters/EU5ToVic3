#include "NamedColorLoader/NamedColorLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
}

TEST(EU5World_NamedColorLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::NamedColorLoader loader;

	EXPECT_TRUE(loader.getColorFactory().getRegisteredColors().empty());
}

TEST(EU5World_NamedColorLoaderTests, colorsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tmap_FRA = rgb { 20 50 210 }\n";
	input << "\tmap_ENG = hsv360 { 0 100 100 }\n";
	input << "}\n";
	EU5::NamedColorLoader loader;
	loader.loadNamedColors(input);

	EXPECT_EQ(2, loader.getColorFactory().getRegisteredColors().size());
	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColorFactory().getColor("map_FRA").outputRgb());
	EXPECT_EQ("= rgb { 255 0 0 }", loader.getColorFactory().getColor("map_ENG").outputRgb());
}

TEST(EU5World_NamedColorLoaderTests, namedColorsCanReferenceEarlierNamedColors)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tmap_FRA = rgb { 20 50 210 }\n";
	input << "\tmap_BRI = map_FRA\n"; // Lazy modders are a thing.
	input << "}\n";
	EU5::NamedColorLoader loader;
	loader.loadNamedColors(input);

	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColorFactory().getColor("map_BRI").outputRgb());
}

TEST(EU5World_NamedColorLoaderTests, brokenColorsAreSkippedWithWarnings)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tbroken_color = rgb { 1 2 }\n";  // two components
	input << "\tanother_broken_color = none\n"; // not a color at all
	input << "\tmap_FRA = rgb { 20 50 210 }\n"; // and we keep going after.
	input << "}\n";
	input << "junk = 7\n";
	EU5::NamedColorLoader loader;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadNamedColors(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(1, loader.getColorFactory().getRegisteredColors().size());
	EXPECT_TRUE(loader.getColorFactory().getRegisteredColors().contains("map_FRA"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Named color broken_color is broken"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Named color another_broken_color is broken"));
}

TEST(EU5World_NamedColorLoaderTests, colorsCanBeLoadedFromInstallation)
{
	EU5::NamedColorLoader loader;
	loader.loadNamedColors(modFS);

	// 11 in the file, 2 broken.
	EXPECT_EQ(9, loader.getColorFactory().getRegisteredColors().size());
	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColorFactory().getColor("map_french").outputRgb());
	EXPECT_EQ("= rgb { 204 204 0 }", loader.getColorFactory().getColor("religion_catholic").outputRgb());
}

TEST(EU5World_NamedColorLoaderTests, outOfRangeColorsAreClampedQuietly)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tmap_SKO = rgb { 300 50 210 }\n";	  // Vanilla ships a few of these. Players can't do anything about it.
	input << "\tmap_FRA = hsv360 { 0 100 100 }\n"; // and others go through untouched.
	input << "\tmap_BRI = map_SKO\n";
	input << "}\n";
	EU5::NamedColorLoader loader;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadNamedColors(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ("= rgb { 255 50 210 }", loader.getColorFactory().getColor("map_SKO").outputRgb());
	EXPECT_EQ("= rgb { 255 0 0 }", loader.getColorFactory().getColor("map_FRA").outputRgb());
	EXPECT_EQ("= rgb { 255 50 210 }", loader.getColorFactory().getColor("map_BRI").outputRgb());
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("Clamping")));
}
