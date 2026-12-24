#include "Loaders/ReleasablesLoader/ReleasablesLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_ReleasablesLoaderTests, DefaultsDefaultToDefaults)
{
	const V3::ReleasablesLoader loader;

	EXPECT_TRUE(loader.getReleasables().empty());
}

TEST(V3World_ReleasablesLoaderTests, ReleasablesCanBeLoadedFromTheGame)
{
	V3::ReleasablesLoader loader;
	loader.loadReleasables(commonItems::ModFilesystem("TestFiles/vic3installation/game", {}));

	EXPECT_THAT(loader.getReleasables(), testing::UnorderedElementsAre("ICL", "IRE"));
}

TEST(V3World_ReleasablesLoaderTests, ModPrefixesAreNotPartOfTheTag)
{
	V3::ReleasablesLoader loader;
	std::stringstream input("REPLACE_OR_CREATE:ICL = { states = { STATE_ICELAND } } IRE = { use_culture_states = yes }");
	loader.loadReleasables(input);

	EXPECT_THAT(loader.getReleasables(), testing::UnorderedElementsAre("ICL", "IRE"));
}
