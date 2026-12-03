#include "CommonFunctions.h"
#include "Output/outMetadataFile/outMetadataFile.h"
#include "Output/outWorld.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_OutWorldTests, VanillaBookmarkStartsIn1836)
{
	DatingData datingData;
	datingData.lastEU5Date = date("1337.4.1");

	std::stringstream output;
	OUT::outBookmark(output, Configuration::STARTDATE::Vanilla, datingData);

	EXPECT_EQ(std::string(commonItems::utf8BOM) + "NGame = { START_DATE = \"1836.1.1\" }\n", output.str());
}

TEST(Output_OutWorldTests, DynamicBookmarkStartsWhereEU5Ended)
{
	DatingData datingData;
	datingData.lastEU5Date = date("1337.4.1");

	std::stringstream output;
	OUT::outBookmark(output, Configuration::STARTDATE::Dynamic, datingData);

	EXPECT_EQ(std::string(commonItems::utf8BOM) + "NGame = { START_DATE = \"1337.4.1\" }\n", output.str());
}

TEST(Output_OutMetadataFileTests, MetadataTargets115AndLeavesCulturesAndReligionsAlone)
{
	std::stringstream output;
	OUT::outMetadataFile(output, "observer_1337");
	const auto metadata = output.str();

	EXPECT_THAT(metadata, testing::HasSubstr("\"name\" : \"Converted - observer_1337\""));
	EXPECT_THAT(metadata, testing::HasSubstr("\"supported_game_version\" : \"1.15.*\""));
	// We add our cultures and religions to vanilla's, we don't replace them.
	EXPECT_THAT(metadata, testing::Not(testing::HasSubstr("\"common/cultures\"")));
	EXPECT_THAT(metadata, testing::Not(testing::HasSubstr("\"common/religions\"")));
	// Gone in 1.15.
	EXPECT_THAT(metadata, testing::Not(testing::HasSubstr("common/history/interests")));
	EXPECT_THAT(metadata, testing::Not(testing::HasSubstr("common/history/trade_routes")));
	// Per-tag 1836 history we rewrite.
	for (const auto& path: {"common/country_definitions",
				"common/history/ai",
				"common/history/cultures",
				"common/history/global",
				"common/history/government_setup",
				"common/history/lobbies",
				"common/history/political_movements",
				"common/history/power_blocs",
				"common/history/states",
				"common/history/pops",
				"common/history/trade",
				"common/history/treaties"})
		EXPECT_THAT(metadata, testing::HasSubstr("\"" + std::string(path) + "\""));
}
