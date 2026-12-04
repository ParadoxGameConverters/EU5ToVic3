#include "Loaders/MajorFormablesLoader/MajorFormablesLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_MajorFormablesLoaderTests, DefaultsDefaultToDefaults)
{
	const V3::MajorFormablesLoader loader;

	EXPECT_TRUE(loader.getMajorFormables().empty());
}

TEST(V3World_MajorFormablesLoaderTests, FormablesCanBeLoaded)
{
	V3::MajorFormablesLoader loader;
	loader.loadMajorFormables(commonItems::ModFilesystem("TestFiles/vic3installation/game", {}));

	auto formables = loader.getMajorFormables();

	ASSERT_EQ(3, formables.size());
	EXPECT_TRUE(formables["GER"].isMajor());
	EXPECT_TRUE(formables["GER"].usesCultureStates());
	EXPECT_EQ(5, formables["GER"].getStanzas().size()); // territory and possible are kept apart.
	EXPECT_THAT(formables["GER"].getPossible(), testing::HasSubstr("cu:weder_german"));
}
