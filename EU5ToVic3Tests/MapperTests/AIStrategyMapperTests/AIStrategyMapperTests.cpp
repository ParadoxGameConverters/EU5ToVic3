#include "AIStrategyMapper/AIStrategyMapper.h"
#include "ClayManager/ClayManager.h"
#include "CountryManager/EU5Country.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

V3::ClayManager prepClayManager()
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();
	return clayManager;
}

V3::Country prepCountry(const std::string& eu5Script)
{
	// A belligerent, serf-holding autocracy in STATE_TEST_LAND1.
	std::stringstream input(eu5Script);
	const auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	V3::Country country;
	country.setTag("TAG");
	country.setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.laws = {"law_autocracy", "law_serfdom"};
	data.capitalStateName = "STATE_TEST_LAND1";
	country.setProcessedData(data);
	return country;
}
} // namespace

TEST(Mappers_AIStrategyMapperTests, StrategiesFallBackOnDefaultsAndOverridesWin)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "adm = { ai_strategy_placate_population = { laws = { law_autocracy = 25 } } ai_strategy_resource_expansion = { laws = { law_serfdom = 10 } } "
				"default = "
				"ai_strategy_industrial_expansion }\n";
	input << "dip = { ai_strategy_colonial_expansion = { laws = { law_nonsense = 25 } } default = ai_strategy_maintain_power_balance }\n";
	input << "pol = { ai_strategy_progressive_agenda = { laws = { law_serfdom = 1 } } ai_strategy_reactionary_agenda = { laws = { law_autocracy = 1 } override "
				"= yes } "
				"}\n";
	mappers::AIStrategyMapper mapper;
	mapper.loadMappingRules(input);
	const auto country = prepCountry("");

	EXPECT_THAT(mapper.getAdmStrategies(country, clayManager),
		 testing::UnorderedElementsAre(std::pair<const std::string, int>("ai_strategy_placate_population", 25),
			  std::pair<const std::string, int>("ai_strategy_resource_expansion", 10)));
	EXPECT_THAT(mapper.getDipStrategies(country, clayManager),
		 testing::UnorderedElementsAre(std::pair<const std::string, int>("ai_strategy_maintain_power_balance", 0)));
	EXPECT_THAT(mapper.getPolStrategies(country, clayManager),
		 testing::UnorderedElementsAre(std::pair<const std::string, int>("ai_strategy_reactionary_agenda", 0)));
}
