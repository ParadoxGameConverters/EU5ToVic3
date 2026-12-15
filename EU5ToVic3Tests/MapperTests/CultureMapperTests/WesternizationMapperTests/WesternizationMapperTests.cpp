#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "CultureMapper/WesternizationMapper/WesternizationMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_WesternizationMapperTests, traitsCanBePinged)
{
	mappers::WesternizationMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/westernization.txt");

	mappers::CultureDef culture;
	culture.language = "testtrait";
	culture.heritage = "testtrait2";

	EXPECT_EQ(10, mapper.getWesternizationForCulture(culture));
	EXPECT_EQ(5, mapper.getLiteracyForCulture(culture));
	EXPECT_EQ(5, mapper.getIndustryForCulture(culture));
}

TEST(Mappers_WesternizationMapperTests, MismatchedTraitsReturnMaxValues)
{
	mappers::WesternizationMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/westernization.txt");

	mappers::CultureDef culture;
	culture.language = "testtrait";
	culture.heritage = "testtrait3";

	EXPECT_EQ(10, mapper.getWesternizationForCulture(culture));
	EXPECT_EQ(5, mapper.getLiteracyForCulture(culture));
	EXPECT_EQ(8, mapper.getIndustryForCulture(culture));
}

TEST(Mappers_WesternizationMapperTests, unknownTraitsReturnZeroAndAreNotLinked)
{
	mappers::WesternizationMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/westernization.txt");

	mappers::CultureDef culture;
	culture.name = "random";
	culture.language = "unknown";
	culture.heritage = "unknown2";

	EXPECT_EQ(0, mapper.getWesternizationForCulture(culture));
	EXPECT_EQ(0, mapper.getLiteracyForCulture(culture));
	EXPECT_EQ(0, mapper.getIndustryForCulture(culture));
	EXPECT_FALSE(mapper.isLinked(culture));
}

TEST(Mappers_WesternizationMapperTests, anyKnownTraitLinksACulture)
{
	mappers::WesternizationMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/westernization.txt");

	mappers::CultureDef byLanguage;
	byLanguage.language = "testtrait";
	mappers::CultureDef byHeritage;
	byHeritage.heritage = "testtrait2";
	mappers::CultureDef byTradition;
	byTradition.traditions = {"unknown", "testtrait3"};

	EXPECT_TRUE(mapper.isLinked(byLanguage));
	EXPECT_TRUE(mapper.isLinked(byHeritage));
	EXPECT_TRUE(mapper.isLinked(byTradition));
}
