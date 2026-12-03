#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
}

TEST(EU5World_CoatOfArmsLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::CoatOfArmsLoader loader;

	EXPECT_TRUE(loader.getCoatsOfArms().empty());
	EXPECT_EQ(nullptr, loader.getCoatOfArms("SWE"));
	EXPECT_FALSE(loader.getTexturePath("patterns", "pattern_solid.dds"));
}

TEST(EU5World_CoatOfArmsLoaderTests, coatsOfArmsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "@third = @[1/3]\n";
	input << "SWE = { pattern = \"pattern_solid.dds\" colored_emblem = { texture = \"ce_crown.dds\" instance = { position = { @third 0.5 } } } }\n";
	input << "DAN = { pattern = \"pattern_cross.dds\" }\n";
	input << "template = { template_tricolor = { pattern = list \"simple\" } }\n"; // templates aren't coats.
	EU5::CoatOfArmsLoader loader;
	loader.loadCoatsOfArms(input);

	EXPECT_THAT(loader.getCoatsOfArms(), testing::UnorderedElementsAre(testing::Key("SWE"), testing::Key("DAN")));
	ASSERT_TRUE(loader.getCoatOfArms("SWE"));
	ASSERT_EQ(1, loader.getCoatOfArms("SWE")->getColoredEmblems().size());
	ASSERT_EQ(1, loader.getCoatOfArms("SWE")->getColoredEmblems()[0].getInstances().size());
	EXPECT_THAT(loader.getCoatOfArms("SWE")->getColoredEmblems()[0].getInstances()[0].getPosition(), testing::ElementsAre(0.333333, 0.5));
	EXPECT_EQ("pattern_cross.dds", loader.getCoatOfArms("DAN")->getPattern());
}

TEST(EU5World_CoatOfArmsLoaderTests, laterDefinitionsOverrideEarlierOnes)
{
	std::stringstream input;
	input << "SWE = { pattern = \"pattern_solid.dds\" }\n";
	input << "SWE = { pattern = \"pattern_modded.dds\" }\n"; // a mod has its say.
	EU5::CoatOfArmsLoader loader;
	loader.loadCoatsOfArms(input);

	EXPECT_EQ("pattern_modded.dds", loader.getCoatOfArms("SWE")->getPattern());
}

TEST(EU5World_CoatOfArmsLoaderTests, junkInsteadOfCoatsIsIgnoredWithWarning)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	std::stringstream input;
	input << "SWE = none\n";
	input << "DAN = { pattern = \"pattern_solid.dds\" }\n";
	EU5::CoatOfArmsLoader loader;
	loader.loadCoatsOfArms(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ(nullptr, loader.getCoatOfArms("SWE"));
	EXPECT_TRUE(loader.getCoatOfArms("DAN"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Coat of arms SWE is not a block (= none). Ignoring."));
}

TEST(EU5World_CoatOfArmsLoaderTests, coatsAndTexturesCanBeLoadedFromInstallation)
{
	EU5::CoatOfArmsLoader loader;
	loader.loadCoatsOfArms(modFS);

	EXPECT_THAT(loader.getCoatsOfArms(), testing::UnorderedElementsAre(testing::Key("BJA"), testing::Key("BJA_republic"), testing::Key("sub_quartered")));
	ASSERT_EQ(1, loader.getCoatOfArms("BJA")->getColoredEmblems().size());
	ASSERT_EQ(1, loader.getCoatOfArms("BJA")->getColoredEmblems()[0].getInstances().size());
	EXPECT_THAT(loader.getCoatOfArms("BJA")->getColoredEmblems()[0].getInstances()[0].getPosition(), testing::ElementsAre(0.5, 0.25));

	ASSERT_TRUE(loader.getTexturePath("colored_emblems", "ce_eu5_only.dds"));
	EXPECT_EQ("ce_eu5_only.dds", loader.getTexturePath("colored_emblems", "ce_eu5_only.dds")->filename().string());
	EXPECT_TRUE(loader.getTexturePath("patterns", "pattern_eu5_only.dds"));
	EXPECT_TRUE(loader.getTexturePath("textured_emblems", "te_eu5_only.dds"));
	EXPECT_FALSE(loader.getTexturePath("patterns", "ce_eu5_only.dds")); // wrong folder.
	EXPECT_FALSE(loader.getTexturePath("colored_emblems", "ce_missing_everywhere.dds"));
}

TEST(EU5World_CoatOfArmsLoaderTests, saveMadeCoatsComeThroughTheNameMapAndOverrideInstallation)
{
	std::stringstream installation;
	installation << "SWE = { pattern = \"pattern_solid.dds\" }\n";
	installation << "DAN = { pattern = \"pattern_cross.dds\" }\n";
	std::stringstream save;
	save << "coat_of_arms_manager_name_map = { SWE = 12 NOR = 13 GOT = 99 GAR = bananas }\n"; // GOT points nowhere, GAR is garbage.
	save << "coat_of_arms_manager_database = {\n";
	save << "\t12 = { pattern = \"pattern_made_up.dds\" color1 = rgb { 255 0 0 } }\n";
	save << "\t13 = { pattern = \"pattern_solid.dds\" }\n";
	save << "\t14 = none\n"; // the usual junk.
	save << "}\n";

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	EU5::CoatOfArmsLoader loader;
	loader.loadCoatsOfArms(installation);
	loader.loadDynamicCoatsOfArms(save);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(loader.getCoatsOfArms(), testing::UnorderedElementsAre(testing::Key("SWE"), testing::Key("DAN"), testing::Key("NOR")));
	EXPECT_EQ("pattern_made_up.dds", loader.getCoatOfArms("SWE")->getPattern());
	EXPECT_THAT(loader.getCoatOfArms("SWE")->getColors(), testing::ElementsAre(testing::Pair("color1", "rgb { 255 0 0 }")));
	EXPECT_EQ("pattern_cross.dds", loader.getCoatOfArms("DAN")->getPattern());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Save's coat of arms GOT points to 99, which isn't there. Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Save's coat of arms GAR has a nonsensical ID bananas. Ignoring."));
}
