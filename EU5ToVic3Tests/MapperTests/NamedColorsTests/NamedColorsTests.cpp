#include "Mappers/NamedColors/NamedColors.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_NamedColorsTests, colorsCanBeLoaded)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tnamed_colors_test_red = rgb { 255 0 0 }\n";
	input << "\tnamed_colors_test_blue = hsv { 0.66 1 1 }\n";
	input << "}\n";
	mappers::NamedColors namedColors;
	namedColors.loadColors(input, "colors.txt");

	// Named colors go straight into the global factory.
	ASSERT_TRUE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_red"));
	EXPECT_EQ(commonItems::Color(std::array{255, 0, 0}), laFabricaDeColor.getRegisteredColors().at("named_colors_test_red"));
	EXPECT_TRUE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_blue"));
}

TEST(Mappers_NamedColorsTests, brokenColorsAreSkipped)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tnamed_colors_test_broken = rgb { what }\n"; // some mod's idea of a color
	input << "\tnamed_colors_test_none = none\n";
	input << "\tnamed_colors_test_green = rgb { 0 255 0 }\n";
	input << "}\n";
	mappers::NamedColors namedColors;
	namedColors.loadColors(input, "colors.txt");

	EXPECT_TRUE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_green"));
}

TEST(Mappers_NamedColorsTests, colorsCanBeLoadedFromInstallation)
{
	const commonItems::ModFilesystem modFS("TestFiles/vic3installation/game", {});
	mappers::NamedColors namedColors;

	const std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	namedColors.loadColors(modFS);
	std::cout.rdbuf(cout_buffer);

	EXPECT_TRUE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_gold"));
	EXPECT_FALSE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_ignored"));
	EXPECT_THAT(log.str(), testing::HasSubstr("Vic3 named color named_colors_test_mud in 00_test_colors.txt is broken"));
}
