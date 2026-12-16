#include "CommonFunctions.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});

EU5::EU5LocalizationLoader prepLoader()
{
	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " key1: \"value 1\" # comment\n";
	input << " key2: \"value \"subquoted\" 2\"\n";
	input << " key3:0 \"versioned value 3\"\n";
	std::stringstream input2;
	input2 << commonItems::utf8BOM << "l_french:\n";
	input2 << " key1: \"valuee 1\"\n";
	input2 << " key2: \"valuee \"subquoted\" 2\"\n";
	std::stringstream input3;
	input3 << commonItems::utf8BOM << "l_english:\n";
	input3 << " key1: \"another value 1\"\n"; // <- doesn't override without replace.

	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);
	locs.loadLocalizations(input2);
	locs.loadLocalizations(input3);

	return locs;
}
} // namespace

TEST(EU5World_EU5LocalizationLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::EU5LocalizationLoader locs;

	EXPECT_EQ(0, locs.size());
	EXPECT_FALSE(locs.getTextInEachLanguage("key1"));
	EXPECT_FALSE(locs.getTextForKey("key1", "english"));
}

TEST(EU5World_EU5LocalizationLoaderTests, localizationsCanBeLoadedAndMatched)
{
	const auto locs = prepLoader();

	EXPECT_EQ("value 1", locs.getTextForKey("key1", "english"));
	EXPECT_EQ("value \"subquoted\" 2", locs.getTextForKey("key2", "english"));
	EXPECT_EQ("versioned value 3", locs.getTextForKey("key3", "english"));
	EXPECT_EQ("valuee 1", locs.getTextForKey("key1", "french"));
	EXPECT_EQ("valuee \"subquoted\" 2", locs.getTextForKey("key2", "french"));
}

TEST(EU5World_EU5LocalizationLoaderTests, localizationsReturnEnglishForMissingLanguage)
{
	const auto locs = prepLoader();

	EXPECT_EQ("value 1", locs.getTextForKey("key1", "korean"));
	EXPECT_EQ("versioned value 3", locs.getTextForKey("key3", "french"));
}

TEST(EU5World_EU5LocalizationLoaderTests, localizationsReturnNulloptForMissingKey)
{
	const auto locs = prepLoader();

	EXPECT_FALSE(locs.getTextForKey("key9", "english"));
	EXPECT_FALSE(locs.getTextInEachLanguage("key9"));
}

TEST(EU5World_EU5LocalizationLoaderTests, localizationsCanBeReturnedInEachLanguage)
{
	const auto locs = prepLoader();

	const auto& locMap = locs.getTextInEachLanguage("key1");
	ASSERT_TRUE(locMap);
	EXPECT_EQ(2, locMap->size());
	EXPECT_EQ("value 1", locMap->at("english"));
	EXPECT_EQ("valuee 1", locMap->at("french"));
}

TEST(EU5World_EU5LocalizationLoaderTests, replaceStreamsOverrideExistingLocalizations)
{
	auto locs = prepLoader();
	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " key1: \"replaced value 1\"\n";
	locs.loadLocalizationsWithReplace(input);

	EXPECT_EQ("replaced value 1", locs.getTextForKey("key1", "english"));
	EXPECT_EQ("valuee 1", locs.getTextForKey("key1", "french"));
}

TEST(EU5World_EU5LocalizationLoaderTests, malformedLinesAreSkipped)
{
	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " # FRA: \"commented out\"\n";
	input << "\tFRA: \"France\"\n"; // tabs are fine
	input << " broken_line: \"unterminated\n";
	input << " this is not a key: \"nor is this loc\"\n";
	input << " no_quotes: whatever\n";
	input << " no_colon \"at all\"\n";
	input << " empty_value: \"\"\n";
	input << "\n";
	input << " ENG: \"England\"\n"; // and we keep going after all that.
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);

	EXPECT_EQ(2, locs.size());
	EXPECT_EQ("France", locs.getTextForKey("FRA", "english"));
	EXPECT_EQ("England", locs.getTextForKey("ENG", "english"));
}

TEST(EU5World_EU5LocalizationLoaderTests, streamsWithoutLanguageHeaderAreIgnored)
{
	std::stringstream input;
	input << " FRA: \"France\"\n";
	input << " ENG: \"England\"\n";
	std::stringstream input2;
	input2 << "l_:\n"; // a language with no name.
	input2 << " FRA: \"France\"\n";
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);
	locs.loadLocalizations(input2);

	EXPECT_EQ(0, locs.size());
}

TEST(EU5World_EU5LocalizationLoaderTests, headerCanHideBehindCommentsAndEmptyLines)
{
	std::stringstream input;
	input << commonItems::utf8BOM << "\n";
	input << "# Made by a modder\n";
	input << "l_german:\n";
	input << " FRA: \"Frankreich\"\n";
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);

	EXPECT_EQ("Frankreich", locs.getTextForKey("FRA", "german"));
}

TEST(EU5World_EU5LocalizationLoaderTests, localizationsCanBeLoadedFromInstallation)
{
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(modFS);

	EXPECT_EQ("French", locs.getTextForKey("FRA_ADJ", "english"));
	EXPECT_EQ("Catholicisme", locs.getTextForKey("catholic", "french"));
	EXPECT_EQ("France", locs.getTextForKey("FRA", "french"));
	EXPECT_EQ("Jomini", locs.getTextForKey("jomini_key", "english")); // in_game/localization is read too.
	EXPECT_FALSE(locs.getTextForKey("broken_line", "english"));
}

TEST(EU5World_EU5LocalizationLoaderTests, installationReplaceFoldersOverrideAndEventsAreRead)
{
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(modFS);

	// main_menu says France, in_game/jomini says Not France (and loses as it's late), replace says Kingdom of France and wins.
	EXPECT_EQ("Kingdom of France", locs.getTextForKey("FRA", "english"));
	// Events rename countries, and the names they give (DAI_NGU) are only in their files.
	EXPECT_EQ("Dai Ngu", locs.getTextForKey("DAI_NGU", "english"));
}
