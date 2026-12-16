#include "CoatOfArmsLoader/CoatOfArms.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CoatOfArmsTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::CoatOfArms coa(input, "Coat of arms SWE");

	EXPECT_TRUE(coa.getPattern().empty());
	EXPECT_TRUE(coa.getColors().empty());
	EXPECT_TRUE(coa.getTexturedEmblems().empty());
	EXPECT_TRUE(coa.getColoredEmblems().empty());
	EXPECT_TRUE(coa.getSubs().empty());
	EXPECT_TRUE(coa.getInstances().empty());
	EXPECT_TRUE(coa.getParent().empty());
}

TEST(EU5World_CoatOfArmsTests, coatOfArmsCanBeLoaded)
{
	std::stringstream input;
	input << "pattern = \"pattern_solid.dds\"\n";
	input << "color1 = \"blue\"\n";
	input << "color2 = yellow\n"; // quotes are optional.
	input << "color5 = \"red_mid\"\n";
	input << "colored_emblem = {\n";
	input << "\ttexture = \"ce_crown.dds\"\n";
	input << "\tcolor1 = color2\n"; // a reference to the coat's own color2.
	input << "\tmask = { 1 3 }\n";
	input << "\tinstance = { position = { 0.25 0.5 } scale = { 0.5 -0.5 } rotation = 90 depth = 2.5 }\n";
	input << "\tinstance = { position = { 0.75 0.5 } }\n";
	input << "}\n";
	input << "textured_emblem = { texture = \"te_seal.dds\" }\n";
	const EU5::CoatOfArms coa(input, "Coat of arms SWE");

	EXPECT_EQ("pattern_solid.dds", coa.getPattern());
	EXPECT_THAT(coa.getColors(),
		 testing::UnorderedElementsAre(testing::Pair("color1", "blue"), testing::Pair("color2", "yellow"), testing::Pair("color5", "red_mid")));

	ASSERT_EQ(1, coa.getColoredEmblems().size());
	const auto& emblem = coa.getColoredEmblems()[0];
	EXPECT_EQ("ce_crown.dds", emblem.getTexture());
	EXPECT_THAT(emblem.getColors(), testing::ElementsAre(testing::Pair("color1", "color2")));
	EXPECT_THAT(emblem.getMask(), testing::ElementsAre(1, 3));
	ASSERT_EQ(2, emblem.getInstances().size());
	EXPECT_THAT(emblem.getInstances()[0].getPosition(), testing::ElementsAre(0.25, 0.5));
	EXPECT_THAT(emblem.getInstances()[0].getScale(), testing::ElementsAre(0.5, -0.5)); // flipped.
	EXPECT_EQ(90, emblem.getInstances()[0].getRotation());
	EXPECT_EQ(2.5, emblem.getInstances()[0].getDepth());
	EXPECT_TRUE(emblem.getInstances()[1].getScale().empty()); // Vic3 can fill in its own defaults.
	EXPECT_FALSE(emblem.getInstances()[1].getRotation());

	ASSERT_EQ(1, coa.getTexturedEmblems().size());
	EXPECT_EQ("te_seal.dds", coa.getTexturedEmblems()[0].getTexture());
}

TEST(EU5World_CoatOfArmsTests, subsAreCoatsOfArmsWithParents)
{
	std::stringstream input;
	input << "pattern = \"pattern_solid.dds\"\n";
	input << "sub = {\n";
	input << "\tparent = \"sub_quartered\"\n";
	input << "\tcolor1 = \"red\"\n";
	input << "\tinstance = { offset = { 0.0 0.5 } scale = { 0.5 0.5 } }\n";
	input << "\tsub = { parent = \"sub_border\" }\n"; // A bit of recursion.
	input << "}\n";
	const EU5::CoatOfArms coa(input, "Coat of arms SWE");

	ASSERT_EQ(1, coa.getSubs().size());
	const auto& sub = *coa.getSubs()[0];
	EXPECT_EQ("sub_quartered", sub.getParent());
	EXPECT_THAT(sub.getColors(), testing::ElementsAre(testing::Pair("color1", "red")));
	ASSERT_EQ(1, sub.getInstances().size());
	EXPECT_THAT(sub.getInstances()[0].getOffset(), testing::ElementsAre(0.0, 0.5));
	ASSERT_EQ(1, sub.getSubs().size());
	EXPECT_EQ("sub_border", sub.getSubs()[0]->getParent());
}

TEST(EU5World_CoatOfArmsTests, literalColorsAreSpelledOutAsRgb)
{
	// CK3 exports and other dynamic coats write their colors out.
	std::stringstream input;
	input << "color1 = rgb { 255 0 0 }\n";
	input << "color2 = hsv360 { 0 0 100 }\n";
	input << "color3 = hsv { 0.333333 1.0 1.0 }\n";
	input << "colored_emblem = { texture = \"ce_lion.dds\" color1 = rgb { 0 0 255 } }\n";
	const EU5::CoatOfArms coa(input, "Coat of arms SWE");

	EXPECT_THAT(coa.getColors(),
		 testing::UnorderedElementsAre(testing::Pair("color1", "rgb { 255 0 0 }"),
			  testing::Pair("color2", "rgb { 255 255 255 }"),
			  testing::Pair("color3", "rgb { 0 255 0 }")));
	ASSERT_EQ(1, coa.getColoredEmblems().size());
	EXPECT_THAT(coa.getColoredEmblems()[0].getColors(), testing::ElementsAre(testing::Pair("color1", "rgb { 0 0 255 }")));
}

TEST(EU5World_CoatOfArmsTests, templateListsAndBrokenColorsAreIgnored)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	std::stringstream input;
	input << "pattern = list \"simple\"\n"; // random templates. Nothing to carry.
	input << "color1 = list \"normal_colors\"\n";
	input << "color2 = rgb { 255 0 }\n"; // one short.
	input << "color3 = \"white\"\n";		 // still read after all that.
	input << "colored_emblem = { texture = list \"charge\" color1 = \"red\" }\n";
	input << "pancakes = { 1 2 3 }\n"; // whatever this is.
	const EU5::CoatOfArms coa(input, "Coat of arms SWE");
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(coa.getPattern().empty());
	EXPECT_THAT(coa.getColors(), testing::ElementsAre(testing::Pair("color3", "white")));
	ASSERT_EQ(1, coa.getColoredEmblems().size());
	EXPECT_TRUE(coa.getColoredEmblems()[0].getTexture().empty());
	EXPECT_THAT(coa.getColoredEmblems()[0].getColors(), testing::ElementsAre(testing::Pair("color1", "red")));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Coat of arms SWE color rgb { 255 0 } is broken"));
}
