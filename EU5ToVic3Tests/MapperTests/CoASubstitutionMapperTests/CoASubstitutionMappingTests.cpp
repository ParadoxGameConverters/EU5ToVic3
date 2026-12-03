#include "CoASubstitutionMapper/CoASubstitutionMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CoASubstitutionMappingTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const mappers::CoASubstitutionMapping mapping(input);

	EXPECT_TRUE(mapping.getEU5Textures().empty());
	EXPECT_TRUE(mapping.getVic3Texture().empty());
}

TEST(Mappers_CoASubstitutionMappingTests, texturesCanBeLoaded)
{
	std::stringstream input;
	input << "eu5 = ce_lion_holding_axe.dds eu5 = ce_lion_wide.dds vic3 = ce_lion_rampant.dds weird = { 1 2 }";
	const mappers::CoASubstitutionMapping mapping(input);

	EXPECT_THAT(mapping.getEU5Textures(), testing::UnorderedElementsAre("ce_lion_holding_axe.dds", "ce_lion_wide.dds"));
	EXPECT_EQ("ce_lion_rampant.dds", mapping.getVic3Texture());
}
