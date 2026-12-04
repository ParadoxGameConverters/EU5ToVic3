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
	// Straight from a melted 1341 save: only the first name is quoted, the rest keep their spaces bare.
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\t\"Better Road Builder\"=\"1.6\"\n";
	input << "\tBrandenburg Country Pack=\"1.1\"\n";
	input << "\tFestival 1337 - Multiplayer Gameplay & Balance Overhaul=\"0.5.0\"\n";
	input << "\tProject Ultra: Core=\"1.0.1\"\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"Better Road Builder", "1.6"},
		 {"Brandenburg Country Pack", "1.1"},
		 {"Festival 1337 - Multiplayer Gameplay & Balance Overhaul", "0.5.0"},
		 {"Project Ultra: Core", "1.0.1"}};
	EXPECT_EQ(expected, modNames.getUsedMods());
}

TEST(EU5World_ModNamesTests, modsMissingWhenSavingAreKnownByTheirPath)
{
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\t\"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/\"=\"0.0.0\"\n";
	input << "\tC:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600582579/=\"0.0.0\"\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600623918/", "0.0.0"},
		 {"C:/Program Files (x86)/Steam/steamapps/workshop/content/3450310/3600582579/", "0.0.0"}};
	EXPECT_EQ(expected, modNames.getUsedMods());
}

TEST(EU5World_ModNamesTests, historyOfModsIsIgnored)
{
	std::stringstream input;
	input << "latest_mods_used={\n";
	input << "\tUrban Limit Reworked=\"1.2.2\"\n";
	input << "}\n";
	input << "history_mods_used={\n";
	input << "\t{\n";
	input << "\t\tDynasty Protection X Dynastieschutz=\"1.6.2\"\n";
	input << "\t}\n";
	input << "}\n";
	const EU5::ModNames modNames(input);

	const std::vector<std::pair<std::string, std::string>> expected{{"Urban Limit Reworked", "1.2.2"}};
	EXPECT_EQ(expected, modNames.getUsedMods());
}
