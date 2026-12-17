#include "CultureManager/CultureManager.h"
#include "ProvinceManager/EU5PopManager.h"
#include "ReligionManager/ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::PopManager prepPops()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={ type=nobles estate=nobles_estate culture=1851 status=Primary religion=12 size=0.21861 literacy=38 }\n";
	input << "\t3={ type=burghers estate=burghers_estate culture=1047 religion=12 size=0.35395 }\n";
	input << "\t5={ type=peasants estate=peasants_estate culture=1851 status=Primary religion=12 size=17.13552 }\n";
	input << "\t7=none\n";															  // dead pop.
	input << "\t9={ type=peasants culture=666 religion=999 size=1 }\n"; // culture and religion from a mod that's no longer here.
	input << "\t11={ type=laborers culture=1851 religion=12 }\n";		  // no size, nobody home.
	input << "}\n";
	input << "needed={ { demand=pop_demand wine=0.02046 }={ 22633 102314 } }\n"; // pop demands, which we don't want.

	EU5::PopManager popManager;
	popManager.loadPops(input);
	return popManager;
}

EU5::CultureManager prepCultures()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t1047={ name=finnish culture_definition=finnish }\n";
	input << "\t1851={ name=swedish culture_definition=swedish }\n";
	input << "}\n";
	EU5::CultureManager cultureManager;
	cultureManager.loadCultures(input);
	return cultureManager;
}

EU5::ReligionManager prepReligions()
{
	std::stringstream input;
	input << "database={ 12={ name=catholic definition=catholic group=christian } }\n";
	EU5::ReligionManager religionManager;
	religionManager.loadReligions(input);
	return religionManager;
}
} // namespace

TEST(EU5World_PopManagerTests, defaultManagerIsEmpty)
{
	const EU5::PopManager popManager;

	EXPECT_TRUE(popManager.getPops().empty());
	EXPECT_EQ(nullptr, popManager.getPop(0));
	EXPECT_DOUBLE_EQ(0, popManager.getTotalSize());
}

TEST(EU5World_PopManagerTests, popsCanBeLoadedAndDeadOnesAreSkipped)
{
	const auto popManager = prepPops();

	EXPECT_EQ(4, popManager.getPops().size());
	ASSERT_NE(nullptr, popManager.getPop(0)); // 0 is a perfectly fine ID.
	EXPECT_EQ("nobles", popManager.getPop(0)->getType());
	EXPECT_EQ(nullptr, popManager.getPop(7)); // none.
	EXPECT_NEAR(18.70808, popManager.getTotalSize(), 0.00001);
}

TEST(EU5World_PopManagerTests, popsWithoutSizeAreDroppedButRemembered)
{
	const auto popManager = prepPops();

	EXPECT_EQ(nullptr, popManager.getPop(11));
	EXPECT_TRUE(popManager.isEmptyPop(11));
	EXPECT_FALSE(popManager.isEmptyPop(7)); // dead is not empty.
	EXPECT_FALSE(popManager.isEmptyPop(5)); // nor is a live one.
}

TEST(EU5World_PopManagerTests, popIDsLargerThanIntAreFine)
{
	std::stringstream input;
	input << "database={ 4278327701={ type=peasants size=1 } }\n"; // Above 2,147,483,647. A real pop ID from an 1826 save.
	EU5::PopManager popManager;
	popManager.loadPops(input);

	ASSERT_NE(nullptr, popManager.getPop(4278327701));
	EXPECT_EQ("peasants", popManager.getPop(4278327701)->getType());
}

TEST(EU5World_PopManagerTests, culturesAndReligionsCanBeLinked)
{
	const auto popManager = prepPops();
	popManager.linkCultures(prepCultures());
	popManager.linkReligions(prepReligions());

	EXPECT_EQ("swedish", popManager.getPop(0)->getCulture());
	EXPECT_EQ("finnish", popManager.getPop(3)->getCulture());
	EXPECT_EQ("catholic", popManager.getPop(5)->getReligion());
}

TEST(EU5World_PopManagerTests, brokenCulturesAndReligionsAreLeftEmptyWithWarnings)
{
	const auto popManager = prepPops();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	popManager.linkCultures(prepCultures());
	popManager.linkReligions(prepReligions());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(popManager.getPop(9)->getCulture().empty()); // Location will patch this up later.
	EXPECT_TRUE(popManager.getPop(9)->getReligion().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Culture 666 is referenced by 1 pops but has no definition."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Religion 999 is referenced by 1 pops but has no definition."));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] 1 cultures without a definition are referenced by 1 pops. They'll get their location's culture instead."));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] 1 religions without a definition are referenced by 1 pops. They'll get their location's religion instead."));
}
