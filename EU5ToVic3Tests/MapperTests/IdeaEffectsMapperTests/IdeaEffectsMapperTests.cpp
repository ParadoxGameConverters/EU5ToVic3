#include "IdeaEffectsMapper/IdeaEffectsMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_IdeaEffectsMapperTests, NonsenseIdeasReturnEmptyEffect)
{
	mappers::IdeaEffectsMapper mapper;
	std::stringstream input;
	mapper.loadMappingRules(input);

	const auto effect = mapper.getEffectForIdeas({"idea", "another_idea"});

	EXPECT_EQ(0, effect.literacy);
	EXPECT_EQ(0, effect.adm);
	EXPECT_EQ(0, effect.dip);
	EXPECT_EQ(0, effect.mil);
}

TEST(Mappers_IdeaEffectsMapperTests, effectCanBeCalculatedFromEU5GovernmentElements)
{
	// EU5 has no ideas, but a policy, a privilege and a societal value leaning do just as well.
	mappers::IdeaEffectsMapper mapper;
	std::stringstream input;
	input << "secular_education = { literacy = 1 adm = 2 dip = 3 mil = 4 ig = iggroup1 ig = iggroup2 noig = noiggroup1 noig = noiggroup2 }\n";
	input << "magdeburg_rights = { literacy = 3 adm = 4 dip = -5 mil = -6 ig = iggroup3 noig = iggroup1 noig = noiggroup2 }\n"; // cancelling out iggroup1
	input << "serfdom = { garbage = yes literacy = nonsense }\n";
	mapper.loadMappingRules(input);

	const auto effect = mapper.getEffectForIdeas({"secular_education", "magdeburg_rights", "serfdom", "monarchy"});

	EXPECT_EQ(4, effect.literacy);
	EXPECT_EQ(6, effect.adm);
	EXPECT_EQ(-2, effect.dip);
	EXPECT_EQ(-2, effect.mil);
	// Nobody is liked twice, so nobody rules.
	EXPECT_TRUE(effect.rulingInterestGroups.empty());
	EXPECT_FALSE(effect.strongestInterestGroup);
}

TEST(Mappers_IdeaEffectsMapperTests, doubleBoostedInterestGroupBecomesRuling)
{
	mappers::IdeaEffectsMapper mapper;
	std::stringstream input;
	input << "aristocracy = { ig = iggroup1 ig = iggroup2 }\n";				// iggroup1 gets boosted twice
	input << "primacy_of_nobility = { ig = iggroup1 noig = iggroup2}\n"; // cancelling out iggroup2
	mapper.loadMappingRules(input);

	const auto effect = mapper.getEffectForIdeas({"aristocracy", "primacy_of_nobility"});

	EXPECT_THAT(effect.rulingInterestGroups, testing::UnorderedElementsAre("iggroup1"));
}

TEST(Mappers_IdeaEffectsMapperTests, StrongestInterestGroupHasTheMostPointsNotTheFirstName)
{
	mappers::IdeaEffectsMapper mapper;
	std::stringstream input;
	input << "aristocracy = { ig = ig_landowners ig = ig_devout }\n";
	input << "serfdom = { ig = ig_landowners ig = ig_devout }\n";
	input << "primacy_of_nobility = { ig = ig_landowners }\n";
	mapper.loadMappingRules(input);

	const auto effect = mapper.getEffectForIdeas({"aristocracy", "serfdom", "primacy_of_nobility"});

	EXPECT_THAT(effect.rulingInterestGroups, testing::UnorderedElementsAre("ig_devout", "ig_landowners"));
	EXPECT_EQ("ig_landowners", effect.strongestInterestGroup);
}
