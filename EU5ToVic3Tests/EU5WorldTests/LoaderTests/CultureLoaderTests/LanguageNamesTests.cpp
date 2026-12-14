#include "CultureLoader/LanguageNames.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_LanguageNamesTests, namesAreReadInOrderWithoutQuotes)
{
	std::stringstream input;
	input << "= { name_john Hans \"Jean Paul\" }";
	const EU5::LanguageNames names(input);

	EXPECT_THAT(names.getNames(), testing::ElementsAre("name_john", "Hans", "Jean Paul"));
}

TEST(EU5World_LanguageNamesTests, weightsAndTriggersAreNoNames)
{
	std::stringstream input;
	input << "= { name_john weight = { value = 8 } trigger = { has_culture = english } Hans }";
	const EU5::LanguageNames names(input);

	EXPECT_THAT(names.getNames(), testing::ElementsAre("name_john", "Hans"));
}
