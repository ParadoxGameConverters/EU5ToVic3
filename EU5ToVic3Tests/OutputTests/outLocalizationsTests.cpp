#include "CommonFunctions.h"
#include "CountryManager/EU5Country.h"
#include "Output/outLocalizations/outLocalizations.h"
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

TEST(Output_OutLocalizationsTests, KnownCountriesKeepVanillaLocsInLanguagesVanillaKnows)
{
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	auto dea = std::make_shared<V3::Country>();
	dea->setTag("DEA");
	V3::ProcessedData data;
	data.adjectivesByLanguage = {{"english", "Deadish"}};
	dea->setProcessedData(data);
	const std::map<std::string, std::shared_ptr<V3::Country>> countries{{"SWE", swe}, {"DEA", dea}};

	std::stringstream french;
	OUT::outCountryLocs(french, "french", countries, prepKnownLocs());
	std::stringstream english;
	OUT::outCountryLocs(english, "english", countries, prepKnownLocs());

	EXPECT_THAT(french.str(), testing::Not(testing::HasSubstr(" SWE:")));
	EXPECT_THAT(french.str(), testing::HasSubstr(" DEA: \"DEA\"\n"));			  // vanilla had no french name, and neither do we.
	EXPECT_THAT(french.str(), testing::HasSubstr(" DEA_ADJ: \"Deadish\"\n")); // english stands in.
	EXPECT_THAT(english.str(), testing::Not(testing::HasSubstr(" DEA:")));
	EXPECT_THAT(english.str(), testing::HasSubstr(" DEA_ADJ: \"Deadish\"\n"));
	EXPECT_THAT(english.str(), testing::HasSubstr(" SWE_FLAVOR_TEXT: \"$GENERIC_FLAVOR_TEXT$\"\n"));
}

TEST(Output_OutLocalizationsTests, EU5CountriesOnVanillaTagsGoByVanillaNames)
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

	std::stringstream output;
	OUT::outCountryLocs(output, "english", {{"SWE", swe}}, prepKnownLocs());

	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("Svea")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr(" SWE:")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr(" SWE_ADJ:")));
}

TEST(Output_OutLocalizationsTests, EU5CountriesOnTagsVicDoesNotKnowGoByTheirEU5Names)
{
	// Generated tags have no vanilla names, so EU5's it is - quotes defused.
	const auto eu5Country = std::make_shared<EU5::Country>("SVE", 1);
	auto x01 = std::make_shared<V3::Country>();
	x01->setTag("X01");
	x01->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Svea \"the Great\""}};
	data.adjectivesByLanguage = {{"english", "Svean"}};
	x01->setProcessedData(data);

	std::stringstream output;
	OUT::outCountryLocs(output, "english", {{"X01", x01}}, prepKnownLocs());

	EXPECT_THAT(output.str(), testing::HasSubstr(" X01: \"Svea 'the Great'\"\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr(" X01_ADJ: \"Svean\"\n"));
}

TEST(Output_OutLocalizationsTests, EU5CountriesWithNamesOfTheirOwnKeepThemOnVanillaTags)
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

	std::stringstream output;
	OUT::outCountryLocs(output, "french", {{"SWE", swe}}, prepKnownLocs());

	EXPECT_THAT(output.str(), testing::HasSubstr(" SWE: \"Yuan\"\n")); // english stands in for french.
	EXPECT_THAT(output.str(), testing::HasSubstr(" SWE_ADJ: \"Yuan\"\n"));
}

TEST(Output_OutLocalizationsTests, CultureLocsFallBackSensibly)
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

	std::stringstream english;
	OUT::outCultureLocs(english, "english", cultures, prepKnownLocs());
	std::stringstream german;
	OUT::outCultureLocs(german, "german", cultures, prepKnownLocs());
	std::stringstream french;
	OUT::outCultureLocs(french, "french", cultures, prepKnownLocs());

	EXPECT_EQ(" generated_culture: \"Generated\"\n nameless_culture: \"nameless_culture\"\n", english.str());
	EXPECT_THAT(german.str(), testing::HasSubstr(" generated_culture: \"Generiert\"\n"));
	EXPECT_THAT(german.str(), testing::HasSubstr(" vanilla_culture: \"Vanilla\"\n")); // vanilla has it in english only.
	EXPECT_THAT(french.str(), testing::HasSubstr(" generated_culture: \"Generated\"\n"));
}

TEST(Output_OutLocalizationsTests, ReligionLocsSkipKnownOnes)
{
	mappers::ReligionDef known;
	known.name = "vanilla_culture"; // any key the game knows will do.
	known.skipExport = true;
	mappers::ReligionDef generated;
	generated.name = "lollard";
	generated.locBlock = {{"english", "Lollard"}};

	std::stringstream output;
	OUT::outReligionLocs(output, "english", {{"vanilla_culture", known}, {"lollard", generated}}, prepKnownLocs());

	EXPECT_EQ(" lollard: \"Lollard\"\n", output.str());
}

TEST(Output_OutLocalizationsTests, ColonialRenameDecisionsAreNamedAfterTheirColonialTag)
{
	std::stringstream output;
	OUT::outColonialRenameLocs(output, {{"X00", "PEU"}});

	// $PEU$ is the game's own name for Peru, in whatever language it speaks.
	EXPECT_THAT(output.str(), testing::HasSubstr(" converted_X00_becomes_PEU_decision: \"Become $PEU$\"\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr(" converted_X00_becomes_PEU_decision_desc: \""));
}
