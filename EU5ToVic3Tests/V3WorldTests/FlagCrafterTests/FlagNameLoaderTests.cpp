#include "FlagCrafter/FlagNameLoader/FlagNameLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});
}

TEST(V3World_FlagNameLoaderTests, namesCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "@canton_scale_cross_x = @[ ( 333 / 768 ) + 0.001 ]\n"; // must not leave "333" behind as a coat.
	input << "SWE = { pattern = \"pattern_solid.tga\" instance = { scale = { @canton_scale_cross_x 1 } } }\n";
	input << "REPLACE_OR_CREATE:DAN = { pattern = \"pattern_solid.tga\" }\n";
	V3::FlagNameLoader loader;
	loader.loadKnownFlags(input);

	EXPECT_THAT(loader.getKnownFlags(), testing::UnorderedElementsAre("SWE", "DAN"));
}

TEST(V3World_FlagNameLoaderTests, namesCanBeLoadedFromInstallation)
{
	V3::FlagNameLoader coaLoader;
	coaLoader.loadKnownFlags(modFS, "common/coat_of_arms/coat_of_arms");
	V3::FlagNameLoader flagDefinitionLoader;
	flagDefinitionLoader.loadKnownFlags(modFS, "common/flag_definitions");

	EXPECT_THAT(coaLoader.getKnownFlags(), testing::UnorderedElementsAre("SWE", "NOR", "vanilla_blazon"));
	EXPECT_THAT(flagDefinitionLoader.getKnownFlags(), testing::UnorderedElementsAre("ABC", "SWE"));
}
