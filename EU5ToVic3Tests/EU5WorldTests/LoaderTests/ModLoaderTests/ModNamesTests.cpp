#include "ModLoader/ModNames.h"
#include "gtest/gtest.h"

TEST(EU5World_ModNamesTests, aSaveWithoutModsUsesNone)
{
	std::stringstream input;
	input << "latest_mods_used={ }\n";
	const EU5::ModNames modNames(input);

	EXPECT_TRUE(modNames.getUsedMods().empty());
}

TEST(EU5World_ModNamesTests, usedModsComeInLoadOrderWithTheirVersions)
{
	// As melted from the 1341 save: names with spaces and punctuation are quoted keys.
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\t\"Better Road Builder\"=\"1.6\"\n";
	input << "\t\"Brandenburg Country Pack\"=\"1.1\"\n";
	input << "\t\"Festival 1337 - Multiplayer Gameplay & Balance Overhaul\"=\"0.5.0\"\n";
	input << "\t\"Project Ultra: Core\"=\"1.0.1\"\n";
	input << "\tSimpleMod=\"2\"\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"Better Road Builder", "1.6"},
		 {"Brandenburg Country Pack", "1.1"},
		 {"Festival 1337 - Multiplayer Gameplay & Balance Overhaul", "0.5.0"},
		 {"Project Ultra: Core", "1.0.1"},
		 {"SimpleMod", "2"}};
	EXPECT_EQ(expected, modNames.getUsedMods());
}

TEST(EU5World_ModNamesTests, modsMissingWhenSavingAreKnownByTheirPath)
{
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\t\"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/\"=\"0.0.0\"\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/", "0.0.0"}};
	EXPECT_EQ(expected, modNames.getUsedMods());
}

TEST(EU5World_ModNamesTests, modsDroppedAlongTheWayAreKnownOnceEach)
{
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\t\"Urban Limit Reworked\"=\"1.2.2\"\n";
	input << "}\n";
	input << "history_mods_used={\n";
	input << "\t{\n";
	input << "\t\t\"Dynasty Protection X Dynastieschutz\"=\"1.6.2\"\n";
	input << "\t\t\"Urban Limit Reworked\"=\"1.2.1\"\n";
	input << "\t}\n";
	input << "\t{\n";
	input << "\t\t\"Dynasty Protection X Dynastieschutz\"=\"1.6.3\"\n";
	input << "\t\t\"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/\"=\"0.0.0\"\n";
	input << "\t}\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"Urban Limit Reworked", "1.2.2"}};
	EXPECT_EQ(expected, modNames.getUsedMods());

	// Urban Limit Reworked is still on, Dynasty Protection is gone, in both versions it had.
	const std::map<std::string, std::set<std::string>> expectedDropped{
		 {"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/", {"0.0.0"}},
		 {"Dynasty Protection X Dynastieschutz", {"1.6.2", "1.6.3"}}};
	EXPECT_EQ(expectedDropped, modNames.getDroppedMods());
}
