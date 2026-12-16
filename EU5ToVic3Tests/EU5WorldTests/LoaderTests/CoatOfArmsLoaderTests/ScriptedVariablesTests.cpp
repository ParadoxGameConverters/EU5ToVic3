#include "CoatOfArmsLoader/ScriptedVariables.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_ScriptedVariablesTests, plainScriptPassesThroughUntouched)
{
	const std::string script = "SWE = { pattern = \"pattern_solid.dds\" color1 = \"blue\" }\n";

	EXPECT_EQ(script, EU5::resolveScriptedVariables(script, "test.txt"));
}

TEST(EU5World_ScriptedVariablesTests, definitionsVanishAndUsesBecomeNumbers)
{
	std::stringstream input;
	input << "@half = 0.5\n";
	input << "SWE = { instance = { position = { @half 0.25 } } }\n";

	EXPECT_EQ("\nSWE = { instance = { position = { 0.5 0.25 } } }\n", EU5::resolveScriptedVariables(input.str(), "test.txt"));
}

TEST(EU5World_ScriptedVariablesTests, mathIsDoneOnTheSpot)
{
	std::stringstream input;
	input << "@height = 512\n";
	input << "@ratio = 1.5 # how wide the flags are compared to their height\n";
	input << "@width = @[height*ratio]\n";
	input << "@canton = @[ ( 333 / 768 ) + 0.001 ]\n";				  // spaces and parentheses, as EU5 writes them.
	input << "a = { @width @canton @[width / -4] @[@height] }\n"; // and inline, sometimes with an @ inside.

	EXPECT_EQ("\n # how wide the flags are compared to their height\n\n\na = { 768 0.434594 -192 512 }\n",
		 EU5::resolveScriptedVariables(input.str(), "test.txt"));
}

TEST(EU5World_ScriptedVariablesTests, variablesCanBeRedefinedFurtherDown)
{
	std::stringstream input;
	input << "@size = 1\n";
	input << "a = @size\n";
	input << "@size = 2\n";
	input << "b = @size\n";

	EXPECT_EQ("\na = 1\n\nb = 2\n", EU5::resolveScriptedVariables(input.str(), "test.txt"));
}

TEST(EU5World_ScriptedVariablesTests, quotesAndCommentsAreLeftAlone)
{
	std::stringstream input;
	input << "@half = 0.5\n";
	input << "name = \"mail@example @half\" # @half is half\n";

	EXPECT_EQ("\nname = \"mail@example @half\" # @half is half\n", EU5::resolveScriptedVariables(input.str(), "test.txt"));
}

TEST(EU5World_ScriptedVariablesTests, brokenVariablesBecomeZeroWithWarnings)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	std::stringstream input;
	input << "@broken = @[ 1 / 0 ]\n";		  // the game would choke too.
	input << "@garbage = pancakes\n";		  // not a number.
	input << "a = { @nonsense @[ 2 * ] }\n"; // never defined, and unfinished math.

	const auto resolved = EU5::resolveScriptedVariables(input.str(), "test.txt");
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("\n\na = { 0 0 }\n", resolved);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Script variable @broken in test.txt is broken (division by zero). Dropping it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Script variable @garbage in test.txt is broken"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Script variable use in test.txt is broken (unknown variable @nonsense). Substituting 0."));
}
