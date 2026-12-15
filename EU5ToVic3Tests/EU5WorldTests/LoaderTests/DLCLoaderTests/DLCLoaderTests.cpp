#include "AdvanceLoader/AdvanceLoader.h"
#include "DLCLoader/DLCLoader.h"
#include "gtest/gtest.h"

TEST(EU5World_DLCLoaderTests, DLCsWithGameContentBecomeLayers)
{
	EU5::DLCLoader loader;
	loader.loadDLCs("TestFiles/eu5installation/game");

	// D001_test_dlc has in_game, D002_music_only has nothing but music.
	ASSERT_EQ(1, loader.getDLCs().size());
	EXPECT_EQ("D001_test_dlc", loader.getDLCs()[0].name);
	EXPECT_EQ(std::filesystem::path("TestFiles/eu5installation/game/dlc/D001_test_dlc"), loader.getDLCs()[0].path);
}

TEST(EU5World_DLCLoaderTests, LoadersSeeWhatDLCsBring)
{
	EU5::DLCLoader loader;
	loader.loadDLCs("TestFiles/eu5installation/game");
	const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", loader.getDLCs());

	std::stringstream categories;
	categories << "military = { unlock_unit }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(categories);
	EU5::AdvanceLoader advanceLoader;
	advanceLoader.loadAdvances(modFS, categoryMapper);

	ASSERT_TRUE(advanceLoader.getAdvance("dlc_advance"));
	EXPECT_EQ(2, advanceLoader.getAdvance("dlc_advance")->age);
	EXPECT_EQ("mil", advanceLoader.getAdvance("dlc_advance")->category);
}

TEST(EU5World_DLCLoaderTests, NoDLCFolderMeansNoDLCs)
{
	EU5::DLCLoader loader;
	loader.loadDLCs("TestFiles/nonsense/game");

	EXPECT_TRUE(loader.getDLCs().empty());
}
