#include "CasusBelliMapper/CasusBelliMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_CasusBelliMapperTests, casusBelliMapToDiplomaticPlays)
{
	std::stringstream input;
	input << "link = { vic3 = dp_conquer_state eu5 = cb_conquer_province eu5 = cb_crusade }\n";
	input << "link = { vic3 = dp_independence eu5 = cb_independence_war }\n";
	mappers::CasusBelliMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("dp_conquer_state", mapper.getDiplomaticPlay("cb_conquer_province"));
	EXPECT_EQ("dp_conquer_state", mapper.getDiplomaticPlay("cb_crusade"));
	EXPECT_EQ("dp_independence", mapper.getDiplomaticPlay("cb_independence_war"));
	EXPECT_FALSE(mapper.getDiplomaticPlay("cb_nonsense"));
}

TEST(Mappers_CasusBelliMapperTests, fallbackCanBeRead)
{
	std::stringstream input;
	input << "fallback = dp_humiliation\n";
	input << "link = { vic3 = dp_independence eu5 = cb_independence_war }\n";
	mappers::CasusBelliMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("dp_humiliation", mapper.getFallback());
}

TEST(Mappers_CasusBelliMapperTests, firstLinkWins)
{
	std::stringstream input;
	input << "link = { vic3 = dp_humiliation eu5 = cb_humiliate }\n";
	input << "link = { vic3 = dp_conquer_state eu5 = cb_humiliate }\n";
	mappers::CasusBelliMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("dp_humiliation", mapper.getDiplomaticPlay("cb_humiliate"));
}

TEST(Mappers_CasusBelliMapperTests, linksWithoutPlayAreSkipped)
{
	std::stringstream input;
	input << "link = { eu5 = cb_humiliate }\n";
	input << "link = { vic3 = dp_humiliation eu5 = cb_humiliate }\n";
	mappers::CasusBelliMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("dp_humiliation", mapper.getDiplomaticPlay("cb_humiliate"));
}
