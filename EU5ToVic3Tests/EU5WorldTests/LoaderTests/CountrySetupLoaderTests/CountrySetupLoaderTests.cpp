#include "CountrySetupLoader/CountrySetupLoader.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
}

TEST(EU5World_CountrySetupLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::CountrySetupLoader loader;

	EXPECT_TRUE(loader.getCountrySetups().empty());
	EXPECT_FALSE(loader.containsTag("FRA"));
	EXPECT_FALSE(loader.getColor("FRA"));
	EXPECT_FALSE(loader.getCulture("FRA"));
	EXPECT_FALSE(loader.getReligion("FRA"));
}

TEST(EU5World_CountrySetupLoaderTests, setupsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "FRA = {\n";
	input << "\tcolor = rgb { 20 50 210 }\n";
	input << "\tculture_definition = french\n";
	input << "\treligion_definition = catholic\n";
	input << "}\n";
	input << "PIR = {\n";
	input << "\tcolor = rgb { 116 143 139 }\n"; // Pirates are about nothing in particular.
	input << "}\n";
	EU5::CountrySetupLoader loader;
	loader.loadCountrySetups(input, commonItems::Color::Factory());

	EXPECT_EQ(2, loader.getCountrySetups().size());
	EXPECT_TRUE(loader.containsTag("FRA"));
	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColor("FRA")->outputRgb());
	EXPECT_EQ("french", loader.getCulture("FRA"));
	EXPECT_EQ("catholic", loader.getReligion("FRA"));
	EXPECT_TRUE(loader.getColor("PIR"));
	EXPECT_FALSE(loader.getCulture("PIR"));
	EXPECT_FALSE(loader.getReligion("PIR"));
}

TEST(EU5World_CountrySetupLoaderTests, laterDefinitionsReplaceEarlierOnes)
{
	std::stringstream input;
	input << "FRA = { culture_definition = french }\n";
	input << "FRA = { culture_definition = occitan }\n";
	EU5::CountrySetupLoader loader;
	loader.loadCountrySetups(input, commonItems::Color::Factory());

	EXPECT_EQ("occitan", loader.getCulture("FRA"));
}

TEST(EU5World_CountrySetupLoaderTests, garbageEntriesAreSkippedWithWarnings)
{
	std::stringstream input;
	input << "XXX = none\n";
	input << "FRA = { color = rgb { 20 50 210 } }\n"; // survives its broken neighbor
	input << "YYY = 7\n";
	input << "ZZZ = { culture_definition = french }\n"; // no color

	EU5::CountrySetupLoader loader;
	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadCountrySetups(input, commonItems::Color::Factory());
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(2, loader.getCountrySetups().size());
	EXPECT_TRUE(loader.getColor("FRA"));
	EXPECT_FALSE(loader.getColor("ZZZ"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country setup for XXX is not a block (none). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country setup for YYY is not a block (7). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country setup for ZZZ has no usable color."));
}

TEST(EU5World_CountrySetupLoaderTests, setupsCanBeLoadedFromInstallation)
{
	EU5::NamedColorLoader colors;
	colors.loadNamedColors(modFS);
	EU5::CountrySetupLoader loader;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadCountrySetups(modFS, colors.getColorFactory());
	std::cout.rdbuf(coutBuffer);

	// FRA, ALE and BRT from france.txt, ENG from british_isles.txt. XXX is garbage, and readme's TAG is not a tag.
	EXPECT_EQ(4, loader.getCountrySetups().size());
	EXPECT_FALSE(loader.containsTag("TAG"));
	EXPECT_FALSE(loader.containsTag("XXX"));

	EXPECT_EQ("= rgb { 193 26 14 }", loader.getColor("ENG")->outputRgb());
	EXPECT_EQ("= rgb { 162 116 225 }", loader.getColor("ALE")->outputRgb());
	EXPECT_TRUE(loader.getColor("FRA")); // hsv360, named.
	EXPECT_EQ("norman", loader.getCulture("ALE"));
	EXPECT_EQ("catholic", loader.getReligion("ENG"));
	EXPECT_EQ("breton", loader.getCulture("BRT"));
	EXPECT_FALSE(loader.getColor("BRT"));
	EXPECT_FALSE(loader.getReligion("BRT"));
	EXPECT_THAT(log.str(), testing::HasSubstr("<> 4 country setups loaded."));
}

TEST(EU5World_CountrySetupLoaderTests, formablesLendTheirColorsToTagsNobodyStartsAs)
{
	std::stringstream input;
	input << "ENG = { color = rgb { 200 10 10 } }\n";
	EU5::CountrySetupLoader loader;
	loader.loadCountrySetups(input, commonItems::Color::Factory());

	std::stringstream formables;
	formables << "GBR_f = { level = 4 potential = { always = yes } name = GBR tag = GBR color = rgb { 229 68 82 } }\n";
	formables << "ENG_f = { tag = ENG color = rgb { 1 1 1 } }\n"; // a setup color wins.
	formables << "XXX_f = { color = rgb { 2 2 2 } }\n";			  // whose is this? nobody's.
	loader.loadFormables(formables, commonItems::Color::Factory());

	EXPECT_EQ(2, loader.getFormables().size());
	EXPECT_EQ("= rgb { 229 68 82 }", loader.getColor("GBR")->outputRgb());
	EXPECT_EQ("= rgb { 200 10 10 }", loader.getColor("ENG")->outputRgb());
	EXPECT_FALSE(loader.getColor("XXX"));
}
