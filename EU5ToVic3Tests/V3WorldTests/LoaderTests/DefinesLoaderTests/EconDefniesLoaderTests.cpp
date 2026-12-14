#include "Loaders/DefinesLoader/EconDefinesLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>


TEST(V3World_EconDefinesLoaderTests, EconDefinesCanBeLoaded)
{
	V3::EconDefinesLoader econDefinesLoader;

	EXPECT_EQ(0, econDefinesLoader.getGlobalCP());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getCentralizedPopRatio());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getMeanCivlevel());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getStateTraitStrength());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getPacketFactor());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getIncorporatedModifier());
	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getMinDevPerPop());
	EXPECT_DOUBLE_EQ(1, econDefinesLoader.getMaxDevPerPop());

	econDefinesLoader.loadEconDefines("TestFiles/configurables/economy/econ_defines.txt");

	EXPECT_EQ(1451750, econDefinesLoader.getGlobalCP());
	EXPECT_DOUBLE_EQ(0.975, econDefinesLoader.getCentralizedPopRatio());
	EXPECT_DOUBLE_EQ(80, econDefinesLoader.getMeanCivlevel());
	EXPECT_DOUBLE_EQ(0.5, econDefinesLoader.getStateTraitStrength());
	EXPECT_DOUBLE_EQ(-0.5, econDefinesLoader.getPacketFactor());
	EXPECT_DOUBLE_EQ(-0.3, econDefinesLoader.getIncorporatedModifier());
	EXPECT_DOUBLE_EQ(0.0000016, econDefinesLoader.getMinDevPerPop());
	EXPECT_DOUBLE_EQ(0.002, econDefinesLoader.getMaxDevPerPop());
}

TEST(V3World_EconDefinesLoaderTests, BudgetAndUniversityDefinesComeWithDefaultsAndCanBeLoaded)
{
	// These have working defaults, so that a defines file from before they existed still gives a stable economy.
	V3::EconDefinesLoader econDefinesLoader;

	EXPECT_DOUBLE_EQ(0, econDefinesLoader.getReferencePopulation());
	EXPECT_DOUBLE_EQ(0.65, econDefinesLoader.getMaxEmploymentRatio());
	EXPECT_DOUBLE_EQ(400, econDefinesLoader.getWeeklyWageRate());
	EXPECT_DOUBLE_EQ(2, econDefinesLoader.getTaxPerThousand());
	EXPECT_DOUBLE_EQ(0.5, econDefinesLoader.getUnincorporatedTaxFactor());
	EXPECT_DOUBLE_EQ(0.25, econDefinesLoader.getWealthTaxStep());
	EXPECT_DOUBLE_EQ(0.1, econDefinesLoader.getBudgetMargin());
	EXPECT_DOUBLE_EQ(2, econDefinesLoader.getSchoolsPerUniversity());
	EXPECT_EQ(3, econDefinesLoader.getMaxUniversitiesPerState());

	econDefinesLoader.loadEconDefines("TestFiles/configurables/economy/econ_defines.txt");

	EXPECT_DOUBLE_EQ(500000000, econDefinesLoader.getReferencePopulation());
	EXPECT_DOUBLE_EQ(0.5, econDefinesLoader.getMaxEmploymentRatio());
	EXPECT_DOUBLE_EQ(300, econDefinesLoader.getWeeklyWageRate());
	EXPECT_DOUBLE_EQ(0.84, econDefinesLoader.getTaxPerThousand());
	EXPECT_DOUBLE_EQ(0.4, econDefinesLoader.getUnincorporatedTaxFactor());
	EXPECT_DOUBLE_EQ(0.2, econDefinesLoader.getWealthTaxStep());
	EXPECT_DOUBLE_EQ(0.15, econDefinesLoader.getBudgetMargin());
	EXPECT_DOUBLE_EQ(4, econDefinesLoader.getSchoolsPerUniversity());
	EXPECT_EQ(5, econDefinesLoader.getMaxUniversitiesPerState());
}
