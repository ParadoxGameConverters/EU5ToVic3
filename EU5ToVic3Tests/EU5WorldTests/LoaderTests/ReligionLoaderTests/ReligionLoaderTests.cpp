#include "NamedColorLoader/NamedColorLoader.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionManager/SaveReligion.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});

EU5::ReligionLoader prepStreamLoader()
{
	std::stringstream groups;
	groups << "christian = { color = rgb { 200 200 10 } allow_slaves_of_same_group = no }\n";
	groups << "muslim = { convert_slaves_at_start = yes }\n";
	std::stringstream religions;
	religions << "catholic = { color = rgb { 204 204 0 } group = christian tags = { christian_gfx } }\n";
	religions << "orthodox = { group = christian }\n";
	religions << "sunni = { group = muslim }\n";
	religions << "atheist = { }\n";

	EU5::ReligionLoader loader;
	loader.loadReligionGroups(groups, commonItems::Color::Factory());
	loader.loadReligions(religions, commonItems::Color::Factory());
	return loader;
}
} // namespace

TEST(EU5World_ReligionLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::ReligionLoader loader;

	EXPECT_TRUE(loader.getAllReligions().empty());
	EXPECT_TRUE(loader.getReligionGroups().empty());
	EXPECT_FALSE(loader.getReligion("catholic"));
	EXPECT_FALSE(loader.getGroupForReligion("catholic"));
}

TEST(EU5World_ReligionLoaderTests, religionsCanBeLoadedFromStreams)
{
	const auto loader = prepStreamLoader();

	EXPECT_EQ(4, loader.getAllReligions().size());
	EXPECT_EQ(2, loader.getReligionGroups().size());
	EXPECT_TRUE(loader.containsReligion("catholic"));
	EXPECT_FALSE(loader.containsReligion("christian"));

	const auto& catholic = loader.getReligion("catholic");
	ASSERT_TRUE(catholic);
	EXPECT_EQ("catholic", catholic->name);
	EXPECT_EQ("christian", catholic->group);
	EXPECT_EQ("= rgb { 204 204 0 }", catholic->color->outputRgb());

	EXPECT_EQ("= rgb { 200 200 10 }", loader.getReligionGroups().at("christian").color->outputRgb());
	EXPECT_FALSE(loader.getReligionGroups().at("muslim").color);
}

TEST(EU5World_ReligionLoaderTests, groupsCanBeQueried)
{
	const auto loader = prepStreamLoader();

	EXPECT_EQ("christian", loader.getGroupForReligion("orthodox"));
	EXPECT_EQ("muslim", loader.getGroupForReligion("sunni"));
	EXPECT_FALSE(loader.getGroupForReligion("atheist")); // has no group
	EXPECT_FALSE(loader.getGroupForReligion("nonsense"));

	EXPECT_THAT(loader.getReligionsInGroup("christian"), testing::UnorderedElementsAre("catholic", "orthodox"));
	EXPECT_TRUE(loader.getReligionsInGroup("nonsense").empty());
}

TEST(EU5World_ReligionLoaderTests, saveReligionsFromMissingModsJoinWithTheirGroupAndColor)
{
	// A religion from a removed mod is known only from the save, so its group and color are all we build it from. A group the
	// removed mod brought along is unknown and gets dropped. Religions the installation knows aren't flagged and stay as they are.
	auto loader = prepStreamLoader();
	std::stringstream moddedInput("name=\"kalevan_usko\" definition=kalevan_usko color=rgb { 10 20 30 } group=christian");
	std::stringstream strayInput("name=\"ukon_usko\" definition=ukon_usko group=finnic_pagan");
	std::stringstream knownInput("name=\"catholic\" definition=catholic color=rgb { 1 2 3 } group=muslim");
	const auto modded = std::make_shared<EU5::SaveReligion>(moddedInput, 13);
	const auto stray = std::make_shared<EU5::SaveReligion>(strayInput, 14);
	const auto known = std::make_shared<EU5::SaveReligion>(knownInput, 12);
	modded->setFromMissingMod();
	stray->setFromMissingMod();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.injectSaveReligions({{13, modded}, {14, stray}, {12, known}});
	std::cout.rdbuf(stdOutBuf);

	const auto& kalevanUsko = loader.getReligion("kalevan_usko");
	ASSERT_TRUE(kalevanUsko);
	EXPECT_EQ("christian", kalevanUsko->group);
	EXPECT_EQ("= rgb { 10 20 30 }", kalevanUsko->color->outputRgb());
	ASSERT_TRUE(loader.containsReligion("ukon_usko"));
	EXPECT_FALSE(loader.getGroupForReligion("ukon_usko"));
	EXPECT_FALSE(loader.getReligion("ukon_usko")->color);
	EXPECT_EQ("christian", loader.getGroupForReligion("catholic"));
	EXPECT_EQ("= rgb { 204 204 0 }", loader.getReligion("catholic")->color->outputRgb());

	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Save religion ukon_usko belongs to an unknown religion group finnic_pagan."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[INFO] <> 2 save religions from missing mods joined the installation's."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 save religions from missing mods belong to religion groups we don't know."));
}

TEST(EU5World_ReligionLoaderTests, laterDefinitionsReplaceEarlierOnes)
{
	std::stringstream input;
	input << "catholic = { group = christian }\n";
	input << "catholic = { group = heresy }\n"; // a mod has opinions on catholicism
	EU5::ReligionLoader loader;
	loader.loadReligions(input, commonItems::Color::Factory());

	EXPECT_EQ("heresy", loader.getGroupForReligion("catholic"));
}

TEST(EU5World_ReligionLoaderTests, garbageEntriesAreSkippedWithWarnings)
{
	std::stringstream religions;
	religions << "broken_religion = none\n";
	religions << "catholic = { group = christian }\n";
	religions << "another_broken_religion = 7\n";
	std::stringstream groups;
	groups << "broken_group = none\n";
	groups << "christian = { }\n";

	EU5::ReligionLoader loader;
	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadReligions(religions, commonItems::Color::Factory());
	loader.loadReligionGroups(groups, commonItems::Color::Factory());
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(1, loader.getAllReligions().size());
	EXPECT_EQ("christian", loader.getGroupForReligion("catholic"));
	EXPECT_EQ(1, loader.getReligionGroups().size());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion broken_religion is not a block (none). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion another_broken_religion is not a block (7). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion group broken_group is not a block (none). Ignoring."));
}

TEST(EU5World_ReligionLoaderTests, religionsCanBeLoadedFromInstallation)
{
	EU5::NamedColorLoader colors;
	colors.loadNamedColors(modFS);
	EU5::ReligionLoader loader;
	loader.loadReligions(modFS, colors.getColorFactory());

	EXPECT_EQ(5, loader.getAllReligions().size());
	EXPECT_EQ(2, loader.getReligionGroups().size());
	EXPECT_EQ("christian", loader.getGroupForReligion("catholic"));
	EXPECT_EQ("= rgb { 204 204 0 }", loader.getReligion("catholic")->color->outputRgb());
}

TEST(EU5World_ReligionLoaderTests, installationIsVerifiedAndPatchedUp)
{
	EU5::NamedColorLoader colors;
	colors.loadNamedColors(modFS);
	EU5::ReligionLoader loader;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadReligions(modFS, colors.getColorFactory());
	std::cout.rdbuf(coutBuffer);

	// bogomilism has no color, christian group does.
	ASSERT_TRUE(loader.getReligion("bogomilism")->color);
	EXPECT_EQ("= rgb { 200 200 10 }", loader.getReligion("bogomilism")->color->outputRgb());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion bogomilism has no color. Borrowing one from christian."));

	// sunni has no color, and muslim's color is broken.
	EXPECT_FALSE(loader.getReligion("sunni")->color);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion group muslim color is broken"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion sunni has no color, and neither does its group."));

	// pastafarian points to a group that doesn't exist.
	EXPECT_FALSE(loader.getGroupForReligion("pastafarian"));
	EXPECT_TRUE(loader.getReligion("pastafarian")->color);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion pastafarian belongs to an unknown religion group nonsense_group. Dropping the group."));

	// atheist has nothing at all.
	EXPECT_TRUE(loader.containsReligion("atheist"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion atheist has no religion group."));

	EXPECT_THAT(log.str(), testing::HasSubstr("<> 5 religions in 2 religion groups loaded."));
}
