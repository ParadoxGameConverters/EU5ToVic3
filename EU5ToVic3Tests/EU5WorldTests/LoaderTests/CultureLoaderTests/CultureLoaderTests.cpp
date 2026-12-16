#include "CommonFunctions.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureManager/SaveCulture.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <ranges>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});

template <typename T> std::set<std::string> getKeys(const std::map<std::string, T>& theMap)
{
	std::set<std::string> keys;
	for (const auto& key: theMap | std::views::keys)
		keys.emplace(key);
	return keys;
}

EU5::NamedColorLoader prepColors()
{
	EU5::NamedColorLoader namedColorLoader;
	namedColorLoader.loadNamedColors(modFS);
	return namedColorLoader;
}

EU5::CultureLoader prepStreamLoader()
{
	const commonItems::Color::Factory colorFactory;

	std::stringstream families;
	families << "romance_language_family = { color = rgb { 1 2 3 } }\n";
	std::stringstream languages;
	languages << "french_language = {\n";
	languages << "\tfamily = romance_language_family\n";
	languages << "\tdialects = { francien_dialect = {} norman_dialect = {} }\n";
	languages << "}\n";
	std::stringstream groups;
	groups << "french_group = {}\n";
	groups << "latin_group = { goods_demand_modifier = { wine = 1.2 } }\n";
	std::stringstream cultures;
	cultures << "french = { language = francien_dialect color = rgb { 20 50 210 } culture_groups = { french_group latin_group } }\n";
	cultures << "breton = { language = french_language culture_groups = { french_group } }\n";
	cultures << "dalmatian = { language = dalmatian_language }\n";

	EU5::CultureLoader loader;
	loader.loadLanguageFamilies(families, colorFactory);
	loader.loadLanguages(languages, colorFactory);
	loader.loadCultureGroups(groups);
	loader.loadCultures(cultures, colorFactory);
	return loader;
}
} // namespace

TEST(EU5World_CultureLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::CultureLoader loader;

	EXPECT_TRUE(loader.getCultures().empty());
	EXPECT_TRUE(loader.getCultureGroupNames().empty());
	EXPECT_TRUE(loader.getLanguages().empty());
	EXPECT_TRUE(loader.getLanguageFamilyColors().empty());
	EXPECT_FALSE(loader.containsCulture("french"));
	EXPECT_FALSE(loader.getCultureGroups("french"));
	EXPECT_FALSE(loader.getLanguage("french"));
}

TEST(EU5World_CultureLoaderTests, culturesCanBeLoadedFromStreams)
{
	const auto loader = prepStreamLoader();

	EXPECT_THAT(getKeys(loader.getCultures()), testing::UnorderedElementsAre("french", "breton", "dalmatian"));
	EXPECT_THAT(loader.getCultureGroupNames(), testing::UnorderedElementsAre("french_group", "latin_group"));
	EXPECT_TRUE(loader.containsLanguage("french_language"));
	EXPECT_TRUE(loader.containsDialect("francien_dialect"));
	EXPECT_TRUE(loader.containsDialect("norman_dialect"));
	EXPECT_TRUE(loader.getLanguageFamilyColors().contains("romance_language_family"));
}

TEST(EU5World_CultureLoaderTests, cultureValidityCanBeQueried)
{
	const auto loader = prepStreamLoader();

	EXPECT_TRUE(loader.containsCulture("french"));
	EXPECT_FALSE(loader.containsCulture("french_group"));
	EXPECT_TRUE(loader.containsCultureGroup("french_group"));
	EXPECT_FALSE(loader.containsCultureGroup("french"));
}

TEST(EU5World_CultureLoaderTests, cultureGroupsCanBeQueried)
{
	const auto loader = prepStreamLoader();

	EXPECT_THAT(*loader.getCultureGroups("french"), testing::ElementsAre("french_group", "latin_group"));
	EXPECT_THAT(*loader.getCultureGroups("breton"), testing::ElementsAre("french_group"));
	EXPECT_TRUE(loader.getCultureGroups("dalmatian")->empty());
	EXPECT_FALSE(loader.getCultureGroups("nonsense"));

	EXPECT_THAT(loader.getCulturesInGroup("french_group"), testing::UnorderedElementsAre("french", "breton"));
	EXPECT_THAT(loader.getCulturesInGroup("latin_group"), testing::UnorderedElementsAre("french"));
	EXPECT_TRUE(loader.getCulturesInGroup("nonsense").empty());
}

TEST(EU5World_CultureLoaderTests, languagesResolveThroughDialects)
{
	const auto loader = prepStreamLoader();

	EXPECT_EQ("french_language", loader.getLanguage("french")); // speaks francien_dialect
	EXPECT_EQ("francien_dialect", loader.getDialect("french"));
	EXPECT_EQ("french_language", loader.getLanguage("breton")); // speaks the language itself
	EXPECT_FALSE(loader.getDialect("breton"));
	EXPECT_FALSE(loader.getLanguage("dalmatian")); // speaks something nobody has heard of
	EXPECT_FALSE(loader.getLanguage("nonsense"));

	EXPECT_EQ("french_language", loader.getLanguageForDialect("norman_dialect"));
	EXPECT_FALSE(loader.getLanguageForDialect("french_language"));
	EXPECT_EQ("romance_language_family", loader.getLanguageFamily("french_language"));
	EXPECT_FALSE(loader.getLanguageFamily("francien_dialect"));
}

TEST(EU5World_CultureLoaderTests, colorsCanBeQueried)
{
	const auto loader = prepStreamLoader();

	ASSERT_TRUE(loader.getColor("french"));
	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColor("french")->outputRgb());
	EXPECT_FALSE(loader.getColor("breton")); // stream loading doesn't verify, so no borrowing.
	EXPECT_FALSE(loader.getColor("nonsense"));
}

TEST(EU5World_CultureLoaderTests, laterDefinitionsReplaceEarlierOnes)
{
	std::stringstream input;
	input << "french = { language = french_language culture_groups = { french_group } }\n";
	input << "french = { language = occitan_language }\n"; // a mod redefining french
	EU5::CultureLoader loader;
	loader.loadCultures(input, commonItems::Color::Factory());

	EXPECT_EQ("occitan_language", loader.getCultures().at("french").getLanguage());
	EXPECT_TRUE(loader.getCultures().at("french").getCultureGroups().empty());
}

TEST(EU5World_CultureLoaderTests, garbageEntriesAreSkippedWithWarnings)
{
	std::stringstream cultures;
	cultures << "broken_culture = none\n";
	cultures << "french = { language = french_language }\n"; // survives its broken neighbor
	cultures << "another_broken_culture = 7\n";
	std::stringstream languages;
	languages << "broken_language = none\n";
	languages << "french_language = { }\n";
	std::stringstream groups;
	groups << "broken_group = none\n";
	groups << "french_group = { }\n";

	EU5::CultureLoader loader;
	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadCultures(cultures, commonItems::Color::Factory());
	loader.loadLanguages(languages, commonItems::Color::Factory());
	loader.loadCultureGroups(groups);
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(1, loader.getCultures().size());
	EXPECT_EQ("french_language", loader.getCultures().at("french").getLanguage());
	EXPECT_EQ(1, loader.getLanguages().size());
	EXPECT_THAT(loader.getCultureGroupNames(), testing::ElementsAre("french_group"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture broken_culture is not a block (none). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture another_broken_culture is not a block (7). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Language broken_language is not a block (none). Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture group broken_group is not a block (none). Ignoring."));
}

TEST(EU5World_CultureLoaderTests, culturesCanBeLoadedFromInstallation)
{
	const auto colors = prepColors();
	EU5::CultureLoader loader;
	loader.loadCultures(modFS, colors.getColorFactory());

	EXPECT_THAT(getKeys(loader.getCultures()), testing::UnorderedElementsAre("french", "norman", "breton", "dalmatian", "english", "mute"));
	EXPECT_THAT(loader.getCultureGroupNames(), testing::UnorderedElementsAre("french_group", "latin_group", "british_group"));
	EXPECT_THAT(getKeys(loader.getLanguages()), testing::UnorderedElementsAre("french_language", "english_language", "martian_language"));
	EXPECT_THAT(getKeys(loader.getLanguageFamilyColors()), testing::UnorderedElementsAre("romance_language_family", "germanic_language_family"));

	EXPECT_EQ("french_language", loader.getLanguage("french"));
	EXPECT_EQ("francien_dialect", loader.getDialect("french"));
	EXPECT_EQ("french_language", loader.getLanguage("norman"));
	EXPECT_EQ("germanic_language_family", loader.getLanguageFamily(*loader.getLanguage("english")));
	EXPECT_EQ("= rgb { 20 50 210 }", loader.getColor("french")->outputRgb());
	EXPECT_THAT(loader.getLanguages().at("french_language").getMaleNames(), testing::ElementsAre("name_charles", "name_louis", "Jean-Baptiste", "name_philip"));
}

TEST(EU5World_CultureLoaderTests, installationIsVerifiedAndPatchedUp)
{
	const auto colors = prepColors();
	EU5::CultureLoader loader;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadCultures(modFS, colors.getColorFactory());
	std::cout.rdbuf(coutBuffer);

	// norman's nonsense_group is gone, french_group stays.
	EXPECT_THAT(*loader.getCultureGroups("norman"), testing::ElementsAre("french_group"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture norman belongs to an unknown culture group nonsense_group. Dropping the group."));

	// dalmatian speaks nonsense, but is still a culture.
	EXPECT_TRUE(loader.containsCulture("dalmatian"));
	EXPECT_FALSE(loader.getLanguage("dalmatian"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture dalmatian speaks an unknown language dalmatian_language."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture dalmatian has no color, and neither does its language."));

	// mute speaks nothing at all.
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture mute speaks no language at all."));

	// breton has no color of its own, so it borrows french_language's.
	ASSERT_TRUE(loader.getColor("breton"));
	EXPECT_EQ("= rgb { 10 20 30 }", loader.getColor("breton")->outputRgb());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture breton has no color. Borrowing one from french_language."));

	// families
	EXPECT_FALSE(loader.getLanguageFamilyColors().at("germanic_language_family")); // broken color
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Language martian_language belongs to an unknown language family martian_language_family."));

	EXPECT_THAT(log.str(), testing::HasSubstr("<> 6 cultures, 3 culture groups, 3 languages, 2 dialects and 2 language families loaded."));
}

TEST(EU5World_CultureLoaderTests, saveCulturesJoinAsTheirDefinitionsWithTheirOwnLanguageAndMergedGroup)
{
	// Late in the game whole culture groups merge: latin_group here becomes one culture, stemming from breton. It speaks its own dialect
	// and belongs to the group it merged before anything else. A culture from a removed mod has nothing to stem from but its language.
	auto loader = prepStreamLoader();
	std::stringstream mergedInput("name=\"latin_group\" culture_definition=breton language=norman_dialect merged_culture_group=latin_group");
	std::stringstream orphanInput("name=\"modded\" culture_definition=gone_with_the_mod language=french_language");
	std::stringstream knownInput("name=\"french\" culture_definition=french language=norman_dialect");
	const auto merged = std::make_shared<EU5::SaveCulture>(mergedInput, 2087);
	const auto orphan = std::make_shared<EU5::SaveCulture>(orphanInput, 2088);
	const auto known = std::make_shared<EU5::SaveCulture>(knownInput, 1);

	loader.injectSaveCultures({{2087, merged}, {2088, orphan}, {1, known}});

	ASSERT_TRUE(loader.containsCulture("latin_group"));
	EXPECT_THAT(*loader.getCultureGroups("latin_group"), testing::ElementsAre("latin_group", "french_group"));
	EXPECT_EQ("norman_dialect", *loader.getDialect("latin_group"));
	EXPECT_EQ("french_language", *loader.getLanguage("latin_group"));
	ASSERT_TRUE(loader.containsCulture("modded"));
	EXPECT_TRUE(loader.getCultureGroups("modded")->empty());
	EXPECT_EQ("french_language", *loader.getLanguage("modded"));
	// The installation's own cultures stay as they are.
	EXPECT_EQ("francien_dialect", *loader.getDialect("french"));
}

TEST(EU5World_CultureLoaderTests, locationsKnowTheirNativesAndEmptyOnesHaveNone)
{
	std::stringstream templates;
	templates << "stockholm = { topography = flatland culture = swedish }\n";
	templates << "malaren = { topography = lakes }\n";
	EU5::CultureLoader loader;
	loader.loadNativeCultures(templates);

	EXPECT_THAT(loader.getLocationNativeCultures(), testing::UnorderedElementsAre(testing::Pair("stockholm", "swedish")));
}

TEST(EU5World_CultureLoaderTests, templatesFileWithBOMKeepsItsFirstLocation)
{
	std::stringstream templates;
	templates << commonItems::utf8BOM << "stockholm = { topography = flatland culture = swedish }\n";
	templates << "uppsala = { topography = flatland culture = swedish }\n";
	EU5::CultureLoader loader;
	loader.loadNativeCultures(templates);

	EXPECT_THAT(loader.getLocationNativeCultures(), testing::UnorderedElementsAre(testing::Pair("stockholm", "swedish"), testing::Pair("uppsala", "swedish")));
}
