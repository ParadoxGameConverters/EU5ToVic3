#include "CultureMapper/CultureTraitMapper/CultureTraitMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
mappers::CultureTraitMapper prepMapper()
{
	mappers::CultureTraitMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/culture_trait_heritage_map.txt",
		 "TestFiles/configurables/culture_trait_language_map.txt",
		 "TestFiles/configurables/culture_trait_tradition_map.txt");
	return mapper;
}
} // namespace

TEST(Mappers_CultureTraitMapperTests, noMatchesGiveEmptyOptional)
{
	const auto mapper = prepMapper();

	EXPECT_FALSE(mapper.getTraitsForCulture("nonsense", {"nonsense"}));
	EXPECT_FALSE(mapper.getTraitsForCulture("nonsense", {}, "nonsense_language", "nonsense_dialect"));
	EXPECT_FALSE(mapper.getTraitsForCulture("", {""}, "", ""));
}

TEST(Mappers_CultureTraitMapperTests, heritageMatchOverridesGroupMatch)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("culture1", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_EQ("testtrait", match->getHeritage());
	EXPECT_EQ("testable", match->getEthnicity());
	EXPECT_EQ("gr1", match->getGraphics());
}

TEST(Mappers_CultureTraitMapperTests, heritageGroupMatchMatches)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("undefined", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_EQ("testtrait3", match->getHeritage());
	EXPECT_EQ("testable3", match->getEthnicity());
}

TEST(Mappers_CultureTraitMapperTests, groupsAreTriedInOrder)
{
	const auto mapper = prepMapper();

	// An unmapped group first, then two mapped ones. The first mapped one wins, whatever the order in the file.
	const auto match = mapper.getTraitsForCulture("undefined", {"lost_group", "second_group", "additional_group"});
	ASSERT_TRUE(match);
	EXPECT_EQ("testtrait4", match->getHeritage());
	EXPECT_EQ("test_lang4", match->getLanguage());
	EXPECT_THAT(match->getTraditions(), testing::UnorderedElementsAre("test_trad3", "test_trad4")); // second_group has none, additional_group does.

	const auto match2 = mapper.getTraitsForCulture("undefined", {"additional_group", "second_group"});
	ASSERT_TRUE(match2);
	EXPECT_EQ("testtrait3", match2->getHeritage());
}

TEST(Mappers_CultureTraitMapperTests, dialectBeatsLanguageBeatsGroups)
{
	const auto mapper = prepMapper();

	const auto dialectMatch = mapper.getTraitsForCulture("undefined", {"additional_group"}, "special_language", "special_dialect");
	ASSERT_TRUE(dialectMatch);
	EXPECT_EQ("testtrait6", dialectMatch->getHeritage());
	EXPECT_EQ("test_lang6", dialectMatch->getLanguage());
	EXPECT_THAT(dialectMatch->getTraditions(), testing::UnorderedElementsAre("test_trad7"));

	const auto languageMatch = mapper.getTraitsForCulture("undefined", {"additional_group"}, "special_language", "other_dialect");
	ASSERT_TRUE(languageMatch);
	EXPECT_EQ("testtrait5", languageMatch->getHeritage());
	EXPECT_EQ("test_lang5", languageMatch->getLanguage());
	EXPECT_THAT(languageMatch->getTraditions(), testing::UnorderedElementsAre("test_trad3", "test_trad4")); // traditions fall to the group

	const auto cultureMatch = mapper.getTraitsForCulture("culture1", {"additional_group"}, "special_language", "special_dialect");
	ASSERT_TRUE(cultureMatch);
	EXPECT_EQ("testtrait", cultureMatch->getHeritage());
}

TEST(Mappers_CultureTraitMapperTests, languageMatchOverridesGroupMatch)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("culture1", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_EQ("test_lang", match->getLanguage());
}

TEST(Mappers_CultureTraitMapperTests, languageGroupMatchMatches)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("undefined", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_EQ("test_lang3", match->getLanguage());
}

TEST(Mappers_CultureTraitMapperTests, missingLanguageFallsBackToGreekWithWarning)
{
	const auto mapper = prepMapper();

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto match = mapper.getTraitsForCulture("undefined", {"colonial_group"}, "unmapped_language");
	std::cout.rdbuf(cout_buffer);

	ASSERT_TRUE(match);
	EXPECT_EQ("testtrait8", match->getHeritage());
	EXPECT_EQ("language_greek", match->getLanguage());
	EXPECT_TRUE(match->getTraditions().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] EU5 culture undefined (language: unmapped_language) has no language mapped)"));
}

TEST(Mappers_CultureTraitMapperTests, traditionMatchOverridesGroupMatch)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("culture1", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_THAT(match->getTraditions(), testing::UnorderedElementsAre("test_trad5", "test_trad6"));
}

TEST(Mappers_CultureTraitMapperTests, traditionGroupMatchMatches)
{
	const auto mapper = prepMapper();

	const auto match = mapper.getTraitsForCulture("undefined", {"additional_group"});
	ASSERT_TRUE(match);

	EXPECT_THAT(match->getTraditions(), testing::UnorderedElementsAre("test_trad3", "test_trad4"));
}