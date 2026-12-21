#include "PowerBlocMapper/PowerBlocMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
mappers::PowerBlocMapper loadMapper()
{
	std::stringstream input;
	input << "great_powers_only = yes\n";
	input << "link = { eu5 = tribe eu5 = steppe_horde vic3 = identity_military_treaty_organization }\n";
	input << "link = { eu5 = monarchy vic3 = identity_sovereign_empire }\n";
	input << "link = { eu5 = monarchy vic3 = identity_religious }\n"; // first one wins.
	input << "identity_sovereign_empire = { dlc_principle = principle_defensive_cooperation_1 names = { \"Empire\" \"Imperium\" } }\n";
	input << "identity_military_treaty_organization = { names = { \"Coalition\" } }\n";
	input << "fallback_name = \"Joint Coalition\"\n";
	input << "hre = { identity = identity_sovereign_empire dlc_principle = principle_defensive_cooperation_2 decentralized_identity = "
				"identity_military_treaty_organization decentralized_dlc_principle = principle_police_coordination_2 color = rgb { 150 177 161 } "
				"founded = 962.2.2 name = \"Holy Roman Empire\" }\n";
	mappers::PowerBlocMapper mapper;
	mapper.loadMappingRules(input);
	return mapper;
}
} // namespace

TEST(Mappers_PowerBlocMapperTests, GovernmentsLeadIdentities)
{
	const auto mapper = loadMapper();

	EXPECT_TRUE(mapper.isGreatPowersOnly());
	EXPECT_EQ("identity_military_treaty_organization", mapper.getIdentity("tribe"));
	EXPECT_EQ("identity_military_treaty_organization", mapper.getIdentity("steppe_horde"));
	EXPECT_EQ("identity_sovereign_empire", mapper.getIdentity("monarchy"));
	EXPECT_FALSE(mapper.getIdentity("republic"));
}

TEST(Mappers_PowerBlocMapperTests, IdentitiesMayHaveADLCPrinciple)
{
	const auto mapper = loadMapper();

	EXPECT_EQ("principle_defensive_cooperation_1", mapper.getDLCPrinciple("identity_sovereign_empire"));
	EXPECT_FALSE(mapper.getDLCPrinciple("identity_military_treaty_organization"));
	EXPECT_FALSE(mapper.getDLCPrinciple("identity_religious"));
}

TEST(Mappers_PowerBlocMapperTests, NamesArePickedInTurnWithAFallback)
{
	const auto mapper = loadMapper();

	EXPECT_EQ("Empire", mapper.getName("identity_sovereign_empire", 0));
	EXPECT_EQ("Imperium", mapper.getName("identity_sovereign_empire", 1));
	EXPECT_EQ("Empire", mapper.getName("identity_sovereign_empire", 2));
	EXPECT_EQ("Coalition", mapper.getName("identity_military_treaty_organization", 7));
	EXPECT_EQ("Joint Coalition", mapper.getName("identity_religious", 0));
	EXPECT_EQ("Joint Coalition", mapper.getName("", 0));
}

TEST(Mappers_PowerBlocMapperTests, TheHREHasItsOwnRules)
{
	const auto mapper = loadMapper();

	EXPECT_EQ("identity_sovereign_empire", mapper.getHREIdentity(false));
	EXPECT_EQ("identity_military_treaty_organization", mapper.getHREIdentity(true));
	EXPECT_EQ("principle_defensive_cooperation_2", mapper.getHREDLCPrinciple(false));
	EXPECT_EQ("principle_police_coordination_2", mapper.getHREDLCPrinciple(true));
	EXPECT_EQ(commonItems::Color(std::array{150, 177, 161}), mapper.getHREColor());
	EXPECT_EQ(date("962.2.2"), mapper.getHREFounded());
	EXPECT_EQ("Holy Roman Empire", mapper.getHREName());
}
