#include "CultureMapper/CultureTraitMapper/CultureTraitMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CultureTraitMappingTests, primitivesDefaultsToBlank)
{
	std::stringstream input;
	const mappers::CultureTraitMapping mapping(input);

	EXPECT_TRUE(mapping.getCultures().empty());
	EXPECT_TRUE(mapping.getCultureGroups().empty());
	EXPECT_TRUE(mapping.getLanguages().empty());
	EXPECT_TRUE(mapping.getDialects().empty());
	EXPECT_TRUE(mapping.getLanguage().empty());
	EXPECT_TRUE(mapping.getHeritage().empty());
	EXPECT_TRUE(mapping.getTraditions().empty());
	EXPECT_TRUE(mapping.getObsessions().empty());
	EXPECT_TRUE(mapping.getEthnicity().empty());
	EXPECT_TRUE(mapping.getGraphics().empty());
}

TEST(Mappers_CultureTraitMappingTests, primitivesCanBeLoaded)
{
	std::stringstream input;
	input << "eu5 = culture1 eu5 = culture2 eu5group = group1 eu5group = group2 eu5language = lang1 eu5dialect = dialect1 eu5dialect = dialect2 ";
	input << "heritage = testtrait language = testtrait2 tradition = testtrait3 tradition = testtrait4 ethnicity = testable graphics = something obsession = "
				"tea obsession = wine";
	const mappers::CultureTraitMapping mapping(input);

	EXPECT_THAT(mapping.getCultures(), testing::UnorderedElementsAre("culture1", "culture2"));
	EXPECT_THAT(mapping.getCultureGroups(), testing::UnorderedElementsAre("group1", "group2"));
	EXPECT_THAT(mapping.getLanguages(), testing::UnorderedElementsAre("lang1"));
	EXPECT_THAT(mapping.getDialects(), testing::UnorderedElementsAre("dialect1", "dialect2"));
	EXPECT_EQ("testtrait", mapping.getHeritage());
	EXPECT_EQ("testtrait2", mapping.getLanguage());
	EXPECT_THAT(mapping.getTraditions(), testing::UnorderedElementsAre("testtrait3", "testtrait4"));
	EXPECT_THAT(mapping.getObsessions(), testing::UnorderedElementsAre("tea", "wine"));
	EXPECT_EQ("testable", mapping.getEthnicity());
	EXPECT_EQ("something", mapping.getGraphics());
}