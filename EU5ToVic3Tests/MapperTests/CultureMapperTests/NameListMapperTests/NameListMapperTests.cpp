#include "CultureMapper/NameListMapper/NameListMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_NameListMapperTests, noMatchesGiveEmptyOptional)
{
	mappers::NameListMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/name_list_map.txt");

	EXPECT_FALSE(mapper.getNamesForCulture("nonsense", {"nonsense"}));
	EXPECT_FALSE(mapper.getNamesForCulture("nameless_culture", {})); // its link has no pool and was dropped.
}

TEST(Mappers_NameListMapperTests, cultureMatchMatches)
{
	mappers::NameListMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/name_list_map.txt");

	const auto match = mapper.getNamesForCulture("culture1", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_THAT(match->getNamePools(), testing::ElementsAre("name_list_test1"));
}

TEST(Mappers_NameListMapperTests, cultureGroupMatchMatches)
{
	mappers::NameListMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/name_list_map.txt");

	const auto match = mapper.getNamesForCulture("undefined", {"lost_group", "additional_group"});
	ASSERT_TRUE(match);

	EXPECT_THAT(match->getNamePools(), testing::ElementsAre("name_list_test2"));
}

TEST(Mappers_NameListMapperTests, dialectBeatsLanguageBeatsGroup)
{
	mappers::NameListMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/name_list_map.txt");

	const auto dialectMatch = mapper.getNamesForCulture("undefined", {"additional_group"}, "special_language", "special_dialect");
	ASSERT_TRUE(dialectMatch);
	EXPECT_THAT(dialectMatch->getNamePools(), testing::ElementsAre("name_list_test1", "name_list_test2"));

	const auto languageMatch = mapper.getNamesForCulture("undefined", {"additional_group"}, "special_language");
	ASSERT_TRUE(languageMatch);
	EXPECT_THAT(languageMatch->getNamePools(), testing::ElementsAre("name_list_missing"));
}

TEST(Mappers_NameListMapperTests, emptyGroupsAreSkipped)
{
	mappers::NameListMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/name_list_map.txt");

	const auto match = mapper.getNamesForCulture("undefined", {"", "culture_group"});
	ASSERT_TRUE(match);
	EXPECT_THAT(match->getNamePools(), testing::ElementsAre("name_list_test2"));
}
