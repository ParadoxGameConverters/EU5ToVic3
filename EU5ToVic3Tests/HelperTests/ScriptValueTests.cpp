#include "Helpers/ScriptValue.h"
#include "gtest/gtest.h"

TEST(Helpers_ScriptValueTests, valuesKeepTwoDecimalsAtMost)
{
	// Both come from a converted 1828 save, and Vic3 complained about both.
	EXPECT_EQ("0.7", helpers::formatScriptValue(0.703201));
	EXPECT_EQ("0.65", helpers::formatScriptValue(0.648448));
}

TEST(Helpers_ScriptValueTests, valuesStayReadable)
{
	EXPECT_EQ("0", helpers::formatScriptValue(0.00001)); // not 1e-05
	EXPECT_EQ("0.01", helpers::formatScriptValue(0.01));
	EXPECT_EQ("42.5", helpers::formatScriptValue(42.5));
	EXPECT_EQ("10", helpers::formatScriptValue(10));
	EXPECT_EQ("-0.25", helpers::formatScriptValue(-0.25));
	EXPECT_EQ("0", helpers::formatScriptValue(-0.000001));
}
