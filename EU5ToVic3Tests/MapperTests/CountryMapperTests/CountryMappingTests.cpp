#include "CountryMapper/CountryMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CountryMappingTests, DefaultsDefaultToDefaults)
{
	const mappers::CountryMapping countryMapping;

	EXPECT_FALSE(countryMapping.getEU5Tag());
	EXPECT_FALSE(countryMapping.getV3Tag());
	EXPECT_FALSE(countryMapping.getName());
}

TEST(Mappers_CountryMappingTests, RulesCanBeLoaded)
{
	std::stringstream input;
	input << "eu5 = TAG vic3 = GAT name = \"The Name\"";
	const mappers::CountryMapping countryMapping(input);

	EXPECT_EQ("TAG", *countryMapping.getEU5Tag());
	EXPECT_EQ("GAT", *countryMapping.getV3Tag());
	EXPECT_EQ("The Name", *countryMapping.getName());
}
