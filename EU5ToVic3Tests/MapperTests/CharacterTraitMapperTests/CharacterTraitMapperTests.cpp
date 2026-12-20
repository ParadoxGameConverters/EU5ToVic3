#include "CharacterManager/EU5Character.h"
#include "CharacterTraitMapper/CharacterTraitMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
mappers::CharacterTraitMapper prepMapper()
{
	std::stringstream input;
	input << "personalities = { kind_hearted = charismatic zealot = bigoted }\n";
	input << "conditions = { sickly = sickly drunkard = alcoholic }\n";
	input << "skills = { cannoneer = basic_artillery_commander }\n";
	input << "ruler = { sum = 225 prim = dip trait = masterful_diplomat }\n";
	input << "ruler = { sum = 135 trait = basic_political_operator }\n";
	input << "general = { sum = 180 prim = mil trait = experienced_offensive_planner }\n";
	input << "general = { sum = 135 trait = resupply_commander }\n";
	input << "admiral = { sum = 135 prim = mil trait = basic_naval_commander }\n";
	input << "global = { explorer = explorer }\n";
	input << "incompetency = { inept inexperienced }\n";
	input << "age = { senile }\n";
	input << "disorders = { }\n";
	mappers::CharacterTraitMapper mapper;
	mapper.loadMappingRules(input);
	return mapper;
}

EU5::Character prepCharacter(const std::string& script)
{
	std::stringstream input(script);
	return EU5::Character(input, 1);
}
} // namespace

TEST(Mappers_CharacterTraitMapperTests, EU5TraitsMapToPersonalitiesAndConditions)
{
	const auto mapper = prepMapper();

	EXPECT_EQ("charismatic", mapper.getPersonality("kind_hearted"));
	EXPECT_FALSE(mapper.getPersonality("sickly"));
	EXPECT_EQ("alcoholic", mapper.getCondition("drunkard"));
	EXPECT_FALSE(mapper.getCondition("nonsense"));
	EXPECT_EQ("basic_artillery_commander", mapper.getSkill("cannoneer"));
	EXPECT_FALSE(mapper.getSkill("sickly"));
}

TEST(Mappers_CharacterTraitMapperTests, RulerSkillsRunToThreeHundred)
{
	const auto mapper = prepMapper();

	// 80 + 90.4 + 60 = 230, mostly diplomacy.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 80 dip = 90.4 mil = 60")), testing::UnorderedElementsAre("masterful_diplomat"));
	// 50 + 50 + 50 = 150, nothing in particular.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 50 dip = 50 mil = 50")), testing::UnorderedElementsAre("basic_political_operator"));
	// Not much of a ruler.
	EXPECT_TRUE(mapper.getSkillTraits(prepCharacter("adm = 10 dip = 10 mil = 10")).empty());
}

TEST(Mappers_CharacterTraitMapperTests, GratisTraitsWrapAroundAndSurviveEmptyLists)
{
	const auto mapper = prepMapper();

	EXPECT_EQ("inept", mapper.getGratisIncompetency(0));
	EXPECT_EQ("inexperienced", mapper.getGratisIncompetency(3));
	EXPECT_EQ("inept", mapper.getGratisIncompetency(-5));
	EXPECT_EQ("senile", mapper.getGratisAgeism(12345));
	EXPECT_TRUE(mapper.getGratisDisorder(7).empty());	// an empty list hands out nothing.
	EXPECT_TRUE(mapper.getGratisVeterancy(7).empty()); // and so does a missing one.
}

TEST(Mappers_CharacterTraitMapperTests, CommandersGetCommandSkillsFromTheSameThreeSkills)
{
	const auto mapper = prepMapper();

	// 50 + 60 + 80 = 190, mostly military, on the field.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 50 dip = 60 mil = 80 roles = { { type = GENERAL start = 1820.1.1 } }")),
		 testing::UnorderedElementsAre("experienced_offensive_planner"));
	// Same fellow at sea.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 50 dip = 60 mil = 80 roles = { { type = ADMIRAL start = 1820.1.1 } }")),
		 testing::UnorderedElementsAre("basic_naval_commander"));
	// An explorer sails with admiral skills and is an explorer to boot.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 50 dip = 60 mil = 80 roles = { { type = EXPLORER start = 1820.1.1 } }")),
		 testing::UnorderedElementsAre("basic_naval_commander", "explorer"));
	// A general no more is judged as a ruler.
	EXPECT_THAT(mapper.getSkillTraits(prepCharacter("adm = 50 dip = 60 mil = 80 roles = { { type = GENERAL start = 1800.1.1 end = 1810.1.1 } }")),
		 testing::UnorderedElementsAre("basic_political_operator"));
}
