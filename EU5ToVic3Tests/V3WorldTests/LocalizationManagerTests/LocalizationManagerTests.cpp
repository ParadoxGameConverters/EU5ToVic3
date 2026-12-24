#include "CommonFunctions.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "LocalizationManager/LocalizationManager.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
V3::LocalizationLoader prepKnownLocs()
{
	// The game knows SWE in english and french, and DEA only by name. Culture vanilla_culture is english only.
	V3::LocalizationLoader knownLocs;
	std::stringstream english;
	english << commonItems::utf8BOM << "l_english:\n";
	english << " SWE: \"Sweden\"\n";
	english << " SWE_ADJ: \"Swedish\"\n";
	english << " DEA: \"Dead Land\"\n";
	english << " vanilla_culture: \"Vanilla\"\n";
	knownLocs.scrapeStream(english, "english");
	std::stringstream french;
	french << commonItems::utf8BOM << "l_french:\n";
	french << " SWE: \"Suede\"\n";
	french << " SWE_ADJ: \"Suedois\"\n";
	knownLocs.scrapeStream(french, "french");
	return knownLocs;
}
} // namespace

TEST(V3World_LocalizationManagerTests, KnownCountriesKeepVanillaLocsInLanguagesVanillaKnows)
{
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	auto dea = std::make_shared<V3::Country>();
	dea->setTag("DEA");
	V3::ProcessedData data;
	data.adjectivesByLanguage = {{"english", "Deadish"}};
	dea->setProcessedData(data);
	const std::map<std::string, std::shared_ptr<V3::Country>> countries{{"SWE", swe}, {"DEA", dea}};

	V3::LocalizationManager manager;
	manager.localizeCountries(countries, prepKnownLocs());

	const auto& french = manager.getCountryLocs().at("french");
	EXPECT_FALSE(french.contains("SWE"));
	EXPECT_EQ("DEA", french.at("DEA"));			  // vanilla had no french name, and neither do we.
	EXPECT_EQ("Deadish", french.at("DEA_ADJ")); // english stands in.
	const auto& english = manager.getCountryLocs().at("english");
	EXPECT_FALSE(english.contains("DEA"));
	EXPECT_EQ("Deadish", english.at("DEA_ADJ"));
	EXPECT_EQ("$GENERIC_FLAVOR_TEXT$", english.at("SWE_FLAVOR_TEXT"));
}

TEST(V3World_LocalizationManagerTests, EU5CountriesOnVanillaTagsGoByVanillaNames)
{
	// EU5 "Svea" took over vanilla SWE. Same as in EU4ToVic3, Sweden stays Sweden.
	const auto eu5Country = std::make_shared<EU5::Country>("SWE", 1);
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Svea"}};
	data.adjectivesByLanguage = {{"english", "Svean"}};
	swe->setProcessedData(data);

	V3::LocalizationManager manager;
	manager.localizeCountries({{"SWE", swe}}, prepKnownLocs());

	EXPECT_THAT(manager.getCountryLocs().at("english"), testing::ElementsAre(testing::Key("SWE_FLAVOR_TEXT")));
}

TEST(V3World_LocalizationManagerTests, EU5CountriesOnTagsVicDoesNotKnowGoByTheirEU5Names)
{
	// Generated tags have no vanilla names, so EU5's it is.
	const auto eu5Country = std::make_shared<EU5::Country>("SVE", 1);
	auto x01 = std::make_shared<V3::Country>();
	x01->setTag("X01");
	x01->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Svea"}};
	data.adjectivesByLanguage = {{"english", "Svean"}};
	x01->setProcessedData(data);

	V3::LocalizationManager manager;
	manager.localizeCountries({{"X01", x01}}, prepKnownLocs());

	EXPECT_EQ("Svea", manager.getCountryLocs().at("english").at("X01"));
	EXPECT_EQ("Svean", manager.getCountryLocs().at("english").at("X01_ADJ"));
}

TEST(V3World_LocalizationManagerTests, EU5CountriesWithNamesOfTheirOwnKeepThemOnVanillaTags)
{
	// EU5 SWE went by YUA, the Yuan's name. That was no accident, so it beats vanilla's Sweden.
	const auto eu5Country = std::make_shared<EU5::Country>("SWE", 1);
	eu5Country->setCustomName();
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Yuan"}};
	data.adjectivesByLanguage = {{"english", "Yuan"}};
	swe->setProcessedData(data);

	V3::LocalizationManager manager;
	manager.localizeCountries({{"SWE", swe}}, prepKnownLocs());

	EXPECT_EQ("Yuan", manager.getCountryLocs().at("french").at("SWE")); // english stands in for french.
	EXPECT_EQ("Yuan", manager.getCountryLocs().at("french").at("SWE_ADJ"));
}

TEST(V3World_LocalizationManagerTests, CultureLocsFallBackSensibly)
{
	mappers::CultureDef vanilla;
	vanilla.name = "vanilla_culture";
	vanilla.skipExport = true;
	mappers::CultureDef generated;
	generated.name = "generated_culture";
	generated.locBlock = {{"english", "Generated"}, {"german", "Generiert"}};
	mappers::CultureDef nameless;
	nameless.name = "nameless_culture";
	const std::map<std::string, mappers::CultureDef> cultures{{"vanilla_culture", vanilla}, {"generated_culture", generated}, {"nameless_culture", nameless}};

	V3::LocalizationManager manager;
	manager.localizeCultures(cultures, prepKnownLocs());

	const auto& locs = manager.getCultureLocs();
	EXPECT_THAT(locs.at("english"),
		 testing::ElementsAre(testing::Pair("generated_culture", "Generated"), testing::Pair("nameless_culture", "nameless_culture")));
	EXPECT_EQ("Generiert", locs.at("german").at("generated_culture"));
	EXPECT_EQ("Vanilla", locs.at("german").at("vanilla_culture")); // vanilla has it in english only.
	EXPECT_EQ("Generated", locs.at("french").at("generated_culture"));
}

TEST(V3World_LocalizationManagerTests, ReligionLocsSkipKnownOnes)
{
	mappers::ReligionDef known;
	known.name = "vanilla_culture"; // any key the game knows will do.
	known.skipExport = true;
	mappers::ReligionDef generated;
	generated.name = "lollard";
	generated.locBlock = {{"english", "Lollard"}};

	V3::LocalizationManager manager;
	manager.localizeReligions({{"vanilla_culture", known}, {"lollard", generated}}, prepKnownLocs());

	EXPECT_THAT(manager.getReligionLocs().at("english"), testing::ElementsAre(testing::Pair("lollard", "Lollard")));
}

TEST(V3World_LocalizationManagerTests, NamesOfPeopleTheGameKnowsAreLeftOut)
{
	mappers::CultureDef first;
	first.name = "first_culture";
	first.nameLocBlock = {{"Sven", "Sven"}, {"DEA", "known to the game"}};
	mappers::CultureDef second;
	second.name = "second_culture";
	second.nameLocBlock = {{"Sven", "another Sven"}, {"Olaf", "Olaf"}};

	V3::LocalizationManager manager;
	manager.localizeCultures({{"first_culture", first}, {"second_culture", second}}, prepKnownLocs());

	// The same in every language. The first Sven stays.
	for (const auto& language: {"english", "korean"})
		EXPECT_THAT(manager.getCultureNameLocs().at(language), testing::ElementsAre(testing::Pair("Olaf", "Olaf"), testing::Pair("Sven", "Sven")));
}

TEST(V3World_LocalizationManagerTests, CharactersSpeakEnglishWhereWeHaveNothingElse)
{
	V3::Character character;
	character.localizations = {{"name_sven", {{"english", "Sven"}, {"german", "Schwen"}}},
		 {"name_german_only", {{"german", "Hans"}}},
		 {"DEA", {{"english", "known to the game"}}}};
	V3::ProcessedData data;
	data.characters = {character};
	const auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->setProcessedData(data);

	V3::LocalizationManager manager;
	manager.localizeCharacters({{"SWE", swe}}, prepKnownLocs());

	const auto& locs = manager.getCharacterLocs();
	EXPECT_THAT(locs.at("german"), testing::ElementsAre(testing::Pair("name_german_only", "Hans"), testing::Pair("name_sven", "Schwen")));
	EXPECT_THAT(locs.at("french"), testing::ElementsAre(testing::Pair("name_sven", "Sven")));
}
