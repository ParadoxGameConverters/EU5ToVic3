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

TEST(Mappers_CasusBelliMapperTests, PlayRulesCanBeRead)
{
	std::stringstream input;
	input << "fallback = dp_humiliation\n";
	input << "revolt = dp_revolution\n";
	input << "claimed_capital = { dp_conquer_state = dp_return_state }\n";
	input << "unrecognized_initiators = { dp_make_protectorate = dp_make_tributary }\n";
	input << "other_initiators = { dp_make_tributary = dp_make_protectorate }\n";
	input << "subject_plays = { dp_independence }\n";
	input << "overlord_plays = { dp_reduce_autonomy }\n";
	input << "subjugation_plays = { dp_make_tributary dp_make_protectorate }\n";
	mappers::CasusBelliMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("dp_revolution", mapper.getRevoltPlay());
	EXPECT_TRUE(mapper.isSubjectPlay("dp_independence"));
	EXPECT_FALSE(mapper.isSubjectPlay("dp_reduce_autonomy"));
	EXPECT_TRUE(mapper.isOverlordPlay("dp_reduce_autonomy"));
	EXPECT_TRUE(mapper.isSubjugationPlay("dp_make_tributary"));
	EXPECT_TRUE(mapper.isSubjugationPlay("dp_make_protectorate"));
	EXPECT_FALSE(mapper.isSubjugationPlay("dp_conquer_state"));
	EXPECT_EQ("dp_make_tributary", mapper.fitToInitiator("dp_make_protectorate", true));
	EXPECT_EQ("dp_make_protectorate", mapper.fitToInitiator("dp_make_protectorate", false));
	EXPECT_EQ("dp_make_protectorate", mapper.fitToInitiator("dp_make_tributary", false));
	EXPECT_EQ("dp_conquer_state", mapper.fitToInitiator("dp_conquer_state", true));
	EXPECT_EQ("dp_return_state", mapper.getClaimedCapitalPlay("dp_conquer_state"));
	EXPECT_FALSE(mapper.getClaimedCapitalPlay("dp_humiliation"));
}
