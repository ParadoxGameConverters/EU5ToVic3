#include "CultureLoader/LanguageParser.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_LanguageParserTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::LanguageParser language(input, commonItems::Color::Factory(), "Language french_language");

	EXPECT_FALSE(language.getColor());
	EXPECT_TRUE(language.getFamily().empty());
	EXPECT_TRUE(language.getMaleNames().empty());
	EXPECT_TRUE(language.getFemaleNames().empty());
	EXPECT_TRUE(language.getDynastyNames().empty());
	EXPECT_TRUE(language.getLowbornNames().empty());
	EXPECT_TRUE(language.getDialects().empty());
}

TEST(EU5World_LanguageParserTests, languageCanBeLoaded)
{
	std::stringstream input;
	input << "color = rgb { 10 20 30 }\n";
	input << "family = romance_language_family\n";
	input << "male_names = { name_charles name_louis \"Jean-Baptiste\" }\n";
	input << "female_names = { name_jeanne }\n";
	input << "dynasty_names = { dyn_valois }\n";
	input << "lowborn = { Dupont }\n";
	input << "patronym_suffix = \"patronym_suffix_french\"\n";
	const EU5::LanguageParser language(input, commonItems::Color::Factory(), "Language french_language");

	ASSERT_TRUE(language.getColor());
	EXPECT_EQ("= rgb { 10 20 30 }", language.getColor()->outputRgb());
	EXPECT_EQ("romance_language_family", language.getFamily());
	EXPECT_THAT(language.getMaleNames(), testing::ElementsAre("name_charles", "name_louis", "Jean-Baptiste"));
	EXPECT_THAT(language.getFemaleNames(), testing::ElementsAre("name_jeanne"));
	EXPECT_THAT(language.getDynastyNames(), testing::ElementsAre("dyn_valois"));
	EXPECT_THAT(language.getLowbornNames(), testing::ElementsAre("Dupont"));
}

TEST(EU5World_LanguageParserTests, weightedNameListsAddUpAndLoseTheirWeightsAndTriggers)
{
	std::stringstream input;
	input << "male_names = { name_john name_constantine }\n";
	input << "male_names = {\n";
	input << "\tweight = {\n";
	input << "\t\tvalue = 8\n";
	input << "\t}\n";
	input << "\tname_basil name_leon\n";
	input << "}\n";
	input << "male_names = {\n";
	input << "\ttrigger = { trigger_if = { limit = { exists = root } current_age = age_1_traditions } }\n";
	input << "\tweight = { value = 100 }\n";
	input << "\tname_john\n";
	input << "}\n";
	const EU5::LanguageParser language(input, commonItems::Color::Factory(), "Language french_language");

	EXPECT_THAT(language.getMaleNames(), testing::ElementsAre("name_john", "name_constantine", "name_basil", "name_leon", "name_john"));
}

TEST(EU5World_LanguageParserTests, dialectsAreLanguagesToo)
{
	std::stringstream input;
	input << "male_names = { name_osman }\n";
	input << "dialects = {\n";
	input << "\tturkish_dialect = {}\n";
	input << "\tturkmen_dialect = {\n";
	input << "\t\tmale_names = { Aly Aman }\n";
	input << "\t}\n";
	input << "}\n";
	const EU5::LanguageParser language(input, commonItems::Color::Factory(), "Language french_language");

	ASSERT_EQ(2, language.getDialects().size());
	EXPECT_TRUE(language.getDialects().at("turkish_dialect")->getMaleNames().empty());
	EXPECT_THAT(language.getDialects().at("turkmen_dialect")->getMaleNames(), testing::ElementsAre("Aly", "Aman"));
}

TEST(EU5World_LanguageParserTests, brokenDialectsAreSkippedWithWarning)
{
	std::stringstream input;
	input << "dialects = {\n";
	input << "\tbroken_dialect = yes\n";
	input << "\tnorman_dialect = { male_names = { name_rollo } }\n"; // the broken one does not eat this one.
	input << "}\n";

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const EU5::LanguageParser language(input, commonItems::Color::Factory(), "Language french_language");
	std::cout.rdbuf(coutBuffer);

	ASSERT_EQ(1, language.getDialects().size());
	EXPECT_THAT(language.getDialects().at("norman_dialect")->getMaleNames(), testing::ElementsAre("name_rollo"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Dialect broken_dialect is not a block (yes). Ignoring."));
}
