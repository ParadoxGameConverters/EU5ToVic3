#include "CultureMapper/NameListMapper/NameListMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_NameListMappingTests, primitivesDefaultsToBlank)
{
	std::stringstream input;
	const mappers::NameListMapping mapping(input);

	EXPECT_TRUE(mapping.getCultures().empty());
	EXPECT_TRUE(mapping.getCultureGroups().empty());
	EXPECT_TRUE(mapping.getLanguages().empty());
	EXPECT_TRUE(mapping.getDialects().empty());
	EXPECT_TRUE(mapping.getNamePools().empty());
}

TEST(Mappers_NameListMappingTests, primitivesCanBeLoaded)
{
	std::stringstream input;
	input << "eu5 = culture1 eu5group = group1 eu5language = lang1 eu5dialect = dialect1 name_pool = name_list_test1 name_pool = name_list_test2";
	const mappers::NameListMapping mapping(input);

	EXPECT_THAT(mapping.getCultures(), testing::UnorderedElementsAre("culture1"));
	EXPECT_THAT(mapping.getCultureGroups(), testing::UnorderedElementsAre("group1"));
	EXPECT_THAT(mapping.getLanguages(), testing::UnorderedElementsAre("lang1"));
	EXPECT_THAT(mapping.getDialects(), testing::UnorderedElementsAre("dialect1"));
	EXPECT_THAT(mapping.getNamePools(), testing::ElementsAre("name_list_test1", "name_list_test2"));
}