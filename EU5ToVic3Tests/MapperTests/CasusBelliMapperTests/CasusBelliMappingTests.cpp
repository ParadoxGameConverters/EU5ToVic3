#include "CasusBelliMapper/CasusBelliMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_CasusBelliMappingTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const mappers::CasusBelliMapping mapping(input);

	EXPECT_TRUE(mapping.getDiplomaticPlay().empty());
	EXPECT_TRUE(mapping.getCasusBelli().empty());
}

TEST(Mappers_CasusBelliMappingTests, playAndCasusBelliCanBeRead)
{
	std::stringstream input("vic3 = dp_conquer_state eu5 = cb_conquer_province eu5 = cb_crusade");
	const mappers::CasusBelliMapping mapping(input);

	EXPECT_EQ("dp_conquer_state", mapping.getDiplomaticPlay());
	EXPECT_THAT(mapping.getCasusBelli(), testing::UnorderedElementsAre("cb_conquer_province", "cb_crusade"));
}
