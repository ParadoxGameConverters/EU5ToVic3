#include "AISecretGoalMapper/AISecretGoalMapping.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::pair<std::shared_ptr<V3::Country>, std::shared_ptr<V3::Country>> prepCountries()
{
	auto newCountry = std::make_shared<V3::Country>();
	V3::ProcessedData data;
	data.laws.emplace("law_presidential_republic");
	data.capitalStateName = "STATE_TEST_LAND1";
	data.tier = "city_state";
	data.rivals.emplace("GAT");
	data.rivals.emplace("TAT");
	newCountry->setProcessedData(data);
	std::stringstream gpInput("great_power_rank = 1");
	const auto srcCountry = std::make_shared<EU5::Country>(gpInput, 1);
	newCountry->setSourceCountry(srcCountry);
	newCountry->setTag("TAG");

	auto newCountry2 = std::make_shared<V3::Country>();
	V3::ProcessedData data2;
	data2.laws.emplace("law_theocracy");
	data2.capitalStateName = "STATE_TEST_LAND2";
	data2.tier = "hegemony";
	data2.overlordTag = "TAG";
	newCountry2->setProcessedData(data2);
	const auto srcCountry2 = std::make_shared<EU5::Country>();
	newCountry2->setSourceCountry(srcCountry2);
	newCountry2->setTag("GAT");

	const auto subState = std::make_shared<V3::SubState>();
	subState->addClaim("TAG");
	subState->addClaim("TAT");
	newCountry2->addSubState(subState);

	return std::pair{newCountry, newCountry2};
}

const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

V3::ClayManager prepClayManager()
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	return clayManager;
}

mappers::AISecretGoalMapping makeMapping(const std::string& rules)
{
	std::stringstream input(rules);
	return mappers::AISecretGoalMapping(input);
}

} // namespace

TEST(Mappers_AISecretGoalMappingTests, blankMappingReturnsTrue)
{
	const mappers::AISecretGoalMapping mapping;
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnCapital)
{
	std::stringstream input;
	input << "capital = STATE_TEST_LAND1";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnCapital)
{
	std::stringstream input;
	input << "capital = STATE_TEST_LAND2";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnTargetCapital)
{
	std::stringstream input;
	input << "target_capital = STATE_TEST_LAND2";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnTargetCapital)
{
	std::stringstream input;
	input << "target_capital = STATE_TEST_LAND1";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnCapitalDifferentRegions)
{
	std::stringstream input;
	input << "target_capital_diff_region = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnCapitalDifferentRegions)
{
	std::stringstream input;
	input << "target_capital_diff_region = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnTargetRankLEQ)
{
	std::stringstream input;
	input << "target_rank_leq = 5";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnTargetRankLEQ)
{
	std::stringstream input;
	input << "target_rank_leq = 0";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnTargetRankGEQ)
{
	std::stringstream input;
	input << "target_rank_geq = 0";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnTargetRankGEQ)
{
	std::stringstream input;
	input << "target_rank_geq = 6";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnSubject)
{
	std::stringstream input;
	input << "target_subject = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnSubject)
{
	std::stringstream input;
	input << "target_subject = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnOverlord)
{
	std::stringstream input;
	input << "target_overlord = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnOverlord)
{
	std::stringstream input;
	input << "target_overlord = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnRival)
{
	std::stringstream input;
	input << "target_is_rival = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnRival)
{
	std::stringstream input;
	input << "target_is_rival = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnTargetGP)
{
	std::stringstream input;
	input << "target_gp = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnTargetGP)
{
	std::stringstream input;
	input << "target_gp = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnGP)
{
	std::stringstream input;
	input << "gp = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnGP)
{
	std::stringstream input;
	input << "gp = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnClaim)
{
	std::stringstream input;
	input << "target_is_claimed = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnClaim)
{
	std::stringstream input;
	input << "target_is_claimed = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnRivalClaim)
{
	std::stringstream input;
	input << "target_is_claimed_by_rival = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnRivalClaim)
{
	std::stringstream input;
	input << "target_is_claimed_by_rival = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, matchOnGovernmentFormDifferent)
{
	std::stringstream input;
	input << "gov_form_diff = yes";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, failOnGovernmentFormDifferent)
{
	std::stringstream input;
	input << "gov_form_diff = no";
	const mappers::AISecretGoalMapping mapping(input);


	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_FALSE(mapping.matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, capitalCanBeMatchedByItsRegion)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("capital = region_a").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("capital = region_c").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, countryWithoutCapitalFailsCapitalFilters)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = country->getProcessedData();
	data.capitalStateName.clear();
	country->setProcessedData(data);

	EXPECT_FALSE(makeMapping("capital = region_a").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_capital = region_a").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, capitalsInDifferentSuperRegionsMatchDiffRegion)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.capitalStateName = "STATE_TEST_LAND4";
	target->setProcessedData(data);

	EXPECT_TRUE(makeMapping("target_capital_diff_region = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_capital_diff_region = no").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, capitalWithoutSuperRegionFailsDiffRegionEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.capitalStateName = "STATE_NOWHERE";
	target->setProcessedData(data);

	EXPECT_FALSE(makeMapping("target_capital_diff_region = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_capital_diff_region = no").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, missingCapitalFailsDiffRegionEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.capitalStateName.clear();
	target->setProcessedData(data);

	EXPECT_FALSE(makeMapping("target_capital_diff_region = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_capital_diff_region = no").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, rankBoundsMustBothHold)
{
	const auto& [country, target] = prepCountries(); // city_state against hegemony: the target is 5 tiers above.
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("target_rank_leq = 5 target_rank_geq = 5").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_rank_leq = 5 target_rank_geq = 6").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_rank_leq = 4 target_rank_geq = 0").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, rankDifferenceIsNegativeForLesserTargets)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("target_rank_leq = -5").matchGoal(*target, *country, clayManager));
	EXPECT_FALSE(makeMapping("target_rank_geq = -4").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, unknownTierFailsRankFiltersEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.tier.clear();
	target->setProcessedData(data);

	EXPECT_FALSE(makeMapping("target_rank_leq = 10").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_rank_geq = -10").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, subjectOfAnotherOverlordMatchesTargetSubjectNo)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.overlordTag = "XXX";
	target->setProcessedData(data);

	EXPECT_TRUE(makeMapping("target_subject = no").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_subject = yes").matchGoal(*country, *target, clayManager));
	EXPECT_TRUE(makeMapping("target_overlord = no").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, countryWithoutOverlordFailsOverlordFiltersEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.overlordTag.clear();
	target->setProcessedData(data);

	EXPECT_FALSE(makeMapping("target_subject = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_subject = no").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_overlord = yes").matchGoal(*target, *country, clayManager));
	EXPECT_FALSE(makeMapping("target_overlord = no").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, nonRivalMatchesTargetIsRivalNo)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("target_is_rival = no").matchGoal(*target, *country, clayManager));
	EXPECT_FALSE(makeMapping("target_is_rival = yes").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, countryWithoutEU5SourceFailsGreatPowerFiltersEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	const auto sourceless = std::make_shared<V3::Country>();

	EXPECT_FALSE(makeMapping("gp = yes").matchGoal(*sourceless, *target, clayManager));
	EXPECT_FALSE(makeMapping("gp = no").matchGoal(*sourceless, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_gp = yes").matchGoal(*country, *sourceless, clayManager));
	EXPECT_FALSE(makeMapping("target_gp = no").matchGoal(*country, *sourceless, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, unclaimedTargetMatchesClaimFiltersSetToNo)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("target_is_claimed = no").matchGoal(*target, *country, clayManager));
	EXPECT_FALSE(makeMapping("target_is_claimed = yes").matchGoal(*target, *country, clayManager));
	EXPECT_TRUE(makeMapping("target_is_claimed_by_rival = no").matchGoal(*target, *country, clayManager));
	EXPECT_FALSE(makeMapping("target_is_claimed_by_rival = yes").matchGoal(*target, *country, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, claimsOnAnyOfTheTargetsSubStatesCount)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto bigTarget = std::make_shared<V3::Country>();
	bigTarget->addSubState(std::make_shared<V3::SubState>());
	const auto claimedSubState = std::make_shared<V3::SubState>();
	claimedSubState->addClaim("TAG");
	claimedSubState->addClaim("TAT");
	bigTarget->addSubState(claimedSubState);

	EXPECT_TRUE(makeMapping("target_is_claimed = yes").matchGoal(*country, *bigTarget, clayManager));
	EXPECT_TRUE(makeMapping("target_is_claimed_by_rival = yes").matchGoal(*country, *bigTarget, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, bothClaimFiltersMustHold)
{
	const auto& [country, target] = prepCountries(); // TAG and its rival TAT both claim the target.
	const auto& clayManager = prepClayManager();

	EXPECT_TRUE(makeMapping("target_is_claimed = yes target_is_claimed_by_rival = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("target_is_claimed = yes target_is_claimed_by_rival = no").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, allRepublicsShareOneGovernmentForm)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.laws = {"law_parliamentary_republic"};
	target->setProcessedData(data);

	EXPECT_TRUE(makeMapping("gov_form_diff = no").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("gov_form_diff = yes").matchGoal(*country, *target, clayManager));
}

TEST(Mappers_AISecretGoalMappingTests, countryWithoutGovernmentLawFailsGovFormDiffEitherWay)
{
	const auto& [country, target] = prepCountries();
	const auto& clayManager = prepClayManager();
	auto data = target->getProcessedData();
	data.laws = {"law_serfdom"};
	target->setProcessedData(data);

	EXPECT_FALSE(makeMapping("gov_form_diff = yes").matchGoal(*country, *target, clayManager));
	EXPECT_FALSE(makeMapping("gov_form_diff = no").matchGoal(*country, *target, clayManager));
}
