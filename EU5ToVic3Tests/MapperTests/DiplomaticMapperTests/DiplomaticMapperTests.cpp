#include "DiplomaticMapper/DiplomaticMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_DiplomaticMapperTests, eu5AgreementsMapToVic3Types)
{
	std::stringstream input;
	input << "vassal = { vassal fiefdom }\n";
	input << "personal_union = { personal_union }\n";
	input << "alliance = { alliance }\n";
	input << "crown_land = { }\n"; // nothing maps here.
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("vassal", mapper.getAgreementType("fiefdom"));
	EXPECT_EQ("personal_union", mapper.getAgreementType("personal_union"));
	EXPECT_EQ("alliance", mapper.getAgreementType("alliance"));
	EXPECT_FALSE(mapper.getAgreementType("royal_marriage"));
	EXPECT_FALSE(mapper.getAgreementType("crown_land"));
}

TEST(Mappers_DiplomaticMapperTests, relationshipBoostsCanBeNegativeAndDefaultToNothing)
{
	std::stringstream input;
	input << "10 = { vassal fiefdom }\n";
	input << "50 = { alliance }\n";
	input << "-25 = { embargo_nation }\n";
	input << "+5 = { military_access }\n";
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(10, mapper.getRelationshipBoost("fiefdom"));
	EXPECT_EQ(50, mapper.getRelationshipBoost("alliance"));
	EXPECT_EQ(-25, mapper.getRelationshipBoost("embargo_nation"));
	EXPECT_EQ(5, mapper.getRelationshipBoost("military_access"));
	EXPECT_EQ(0, mapper.getRelationshipBoost("nonsense"));
}

TEST(Mappers_DiplomaticMapperTests, typesAndBoostsDontGetInEachOthersWay)
{
	std::stringstream input;
	input << "vassal = { vassal }\n";
	input << "10 = { vassal }\n";
	input << "vassal = { march }\n"; // a category listed twice merges.
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("vassal", mapper.getAgreementType("vassal"));
	EXPECT_EQ("vassal", mapper.getAgreementType("march"));
	EXPECT_EQ(10, mapper.getRelationshipBoost("vassal"));
	EXPECT_EQ(0, mapper.getRelationshipBoost("march"));
}

TEST(Mappers_DiplomaticMapperTests, agreementsAreKnownByTypeBoostOrBeingIgnored)
{
	std::stringstream input;
	input << "vassal = { vassal }\n";
	input << "25 = { royal_marriage }\n";
	input << "ignore = { trade_access }\n";
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_TRUE(mapper.isKnown("vassal"));
	EXPECT_TRUE(mapper.isKnown("royal_marriage"));
	EXPECT_TRUE(mapper.isKnown("trade_access"));
	EXPECT_FALSE(mapper.getAgreementType("trade_access")); // ignore is no Vic3 type
	EXPECT_EQ(0, mapper.getRelationshipBoost("trade_access"));
	EXPECT_FALSE(mapper.isKnown("lunar_pact"));
}

TEST(Mappers_DiplomaticMapperTests, SubjectTypesFitTheOverlord)
{
	std::stringstream input;
	input << "unrecognized_overlords = { puppet = vassal protectorate = tributary }\n";
	input << "other_overlords = { vassal = puppet tributary = protectorate }\n";
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("vassal", mapper.fitSubjectType("puppet", true));
	EXPECT_EQ("puppet", mapper.fitSubjectType("puppet", false));
	EXPECT_EQ("puppet", mapper.fitSubjectType("vassal", false));
	EXPECT_EQ("vassal", mapper.fitSubjectType("vassal", true));
	EXPECT_EQ("tributary", mapper.fitSubjectType("protectorate", true));
	EXPECT_EQ("protectorate", mapper.fitSubjectType("tributary", false));
	EXPECT_EQ("personal_union", mapper.fitSubjectType("personal_union", true));
}

TEST(Mappers_DiplomaticMapperTests, ArticlesListedFirstAreStronger)
{
	std::stringstream input;
	input << "article_strength = { alliance defensive_pact guarantee_independence }\n";
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_LT(mapper.getArticleStrength("alliance"), mapper.getArticleStrength("defensive_pact"));
	EXPECT_LT(mapper.getArticleStrength("defensive_pact"), mapper.getArticleStrength("guarantee_independence"));
	EXPECT_LT(mapper.getArticleStrength("guarantee_independence"), mapper.getArticleStrength("military_access"));
}

TEST(Mappers_DiplomaticMapperTests, SubjectsSwapLawsAndMayLoseTheirRuler)
{
	std::stringstream input;
	input << "subject_law_swaps = { personal_union = { law_parliamentary_republic = law_monarchy } crown_land = { law_a = law_b law_c = law_d } }\n";
	input << "delete_subject_ruler = { personal_union }\n";
	mappers::DiplomaticMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getSubjectLawSwaps("personal_union"),
		 testing::UnorderedElementsAre(std::pair<const std::string, std::string>{"law_parliamentary_republic", "law_monarchy"}));
	EXPECT_EQ(2, mapper.getSubjectLawSwaps("crown_land").size());
	EXPECT_TRUE(mapper.getSubjectLawSwaps("vassal").empty());
	EXPECT_TRUE(mapper.deletesSubjectRuler("personal_union"));
	EXPECT_FALSE(mapper.deletesSubjectRuler("crown_land"));
}
