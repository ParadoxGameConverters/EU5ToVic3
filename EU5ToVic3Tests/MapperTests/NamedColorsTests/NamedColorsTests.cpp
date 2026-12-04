#include "Mappers/NamedColors/NamedColors.h"
#include "gtest/gtest.h"

TEST(Mappers_NamedColorsTests, colorsCanBeLoaded)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tnamed_colors_test_red = rgb { 255 0 0 }\n";
	input << "\tnamed_colors_test_blue = hsv { 0.66 1 1 }\n";
	input << "}\n";
	mappers::NamedColors namedColors;
	namedColors.loadColors(input);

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
	namedColors.loadColors(input);

	EXPECT_TRUE(laFabricaDeColor.getRegisteredColors().contains("named_colors_test_green"));
}
