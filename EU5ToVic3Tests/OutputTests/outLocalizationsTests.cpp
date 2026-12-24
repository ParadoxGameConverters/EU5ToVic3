#include "Output/outLocalizations/outLocalizations.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_OutLocalizationsTests, QuotesInTextsAreDefused)
{
	std::stringstream output;
	OUT::outLocs(output, {{"X01", "Svea \"the Great\""}, {"X01_ADJ", "Svean"}});

	EXPECT_EQ(" X01: \"Svea 'the Great'\"\n X01_ADJ: \"Svean\"\n", output.str());
}

TEST(Output_OutLocalizationsTests, ColonialRenameDecisionsAreNamedAfterTheirColonialTag)
{
	std::stringstream output;
	OUT::outColonialRenameLocs(output, {{"X00", "PEU"}});

	// $PEU$ is the game's own name for Peru, in whatever language it speaks.
	EXPECT_THAT(output.str(), testing::HasSubstr(" converted_X00_becomes_PEU_decision: \"Become $PEU$\"\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr(" converted_X00_becomes_PEU_decision_desc: \""));
}
