#include "AdvanceLoader/AdvanceLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
mappers::AdvanceCategoryMapper prepCategories()
{
	std::stringstream input;
	input << "military = { unlock_unit land_morale_modifier discipline }\n";
	input << "production = { unlock_building global_merchant_power trade_range_modifier export_efficiency }\n";
	input << "society = { unlock_estate_privilege global_max_literacy }\n";
	input << "ignore = { research_cost icon }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(input);
	return categoryMapper;
}
} // namespace

TEST(EU5World_AdvanceLoaderTests, advancesKnowTheirAgeAndCategory)
{
	std::stringstream input;
	input << "written_alphabet = { age = age_1_traditions research_cost = 2.0 global_max_literacy = 5 unlock_estate_privilege = x }\n"; // society
	input << "pikemen_advance = { age = age_2_renaissance unlock_unit = pikemen }\n";																	// military
	input << "brewery_advance = { age = age_3_discovery unlock_building = brewery }\n";																	// production
	input << "admin_choice = { age = age_6_revolutions for = adm unlock_unit = whatever }\n"; // says it's adm, and it is.
	EU5::AdvanceLoader loader;
	loader.loadAdvances(input, prepCategories());

	ASSERT_EQ(4, loader.getAdvances().size());
	EXPECT_EQ(1, loader.getAdvance("written_alphabet")->age);
	EXPECT_EQ("adm", loader.getAdvance("written_alphabet")->category);
	EXPECT_EQ(2, loader.getAdvance("pikemen_advance")->age);
	EXPECT_EQ("mil", loader.getAdvance("pikemen_advance")->category);
	EXPECT_EQ(3, loader.getAdvance("brewery_advance")->age);
	EXPECT_EQ("dip", loader.getAdvance("brewery_advance")->category);
	EXPECT_EQ(6, loader.getAdvance("admin_choice")->age);
	EXPECT_EQ("adm", loader.getAdvance("admin_choice")->category);
	EXPECT_FALSE(loader.getAdvance("nonsense"));
}

TEST(EU5World_AdvanceLoaderTests, mostVotesDecideTheCategory)
{
	std::stringstream input;
	input << "trade_and_war = { age = age_1_traditions global_merchant_power = 1 trade_range_modifier = 1 land_morale_modifier = 1 }\n";
	input << "even = { age = age_1_traditions export_efficiency = 1 discipline = 1 }\n"; // a draw goes to war.
	EU5::AdvanceLoader loader;
	loader.loadAdvances(input, prepCategories());

	EXPECT_EQ("dip", loader.getAdvance("trade_and_war")->category);
	EXPECT_EQ("mil", loader.getAdvance("even")->category);
}

TEST(EU5World_AdvanceLoaderTests, unknownKeysAreGatheredAndReported)
{
	std::stringstream input;
	input << "rocketry = { age = age_7_space space_program = 1 unlock_unit = rocket }\n";
	input << "moon = { age = age_7_space space_program = 2 lunar_base = yes }\n";
	EU5::AdvanceLoader loader;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadAdvances(input, prepCategories());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(loader.getUnknownKeys(), testing::ElementsAre("lunar_base", "space_program"));
	EXPECT_EQ("mil", loader.getAdvance("rocketry")->category);
	EXPECT_EQ("adm", loader.getAdvance("moon")->category); // nothing we know of.
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] 2 advance keys are not in advance_categories.txt (lunar_base and others). They don't count towards any technology."));
}

TEST(EU5World_AdvanceLoaderTests, garbageAdvancesAreSurvived)
{
	std::stringstream input;
	input << "@variable = 5\n";													// not an advance.
	input << "ageless = { icon = x }\n";										// no age, oldest it is.
	input << "strange_age = { age = age_of_nonsense }\n";					// nothing to read there either.
	input << "modded_age = { age = age_7_space }\n";						// a mod's age is still an age.
	input << "for_whom = { age = age_2_renaissance for = nobody }\n"; // nobody isn't a category.
	EU5::AdvanceLoader loader;
	loader.loadAdvances(input, prepCategories());

	EXPECT_FALSE(loader.getAdvance("@variable"));
	EXPECT_EQ(1, loader.getAdvance("ageless")->age);
	EXPECT_EQ(1, loader.getAdvance("strange_age")->age);
	EXPECT_EQ(7, loader.getAdvance("modded_age")->age);
	EXPECT_EQ("adm", loader.getAdvance("for_whom")->category);
}
