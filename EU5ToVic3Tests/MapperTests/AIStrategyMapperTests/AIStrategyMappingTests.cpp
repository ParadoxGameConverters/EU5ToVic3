#include "AIStrategyMapper/AIStrategyMapping.h"
#include "ClayManager/ClayManager.h"
#include "CountryManager/EU5Country.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"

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

TEST(Mappers_AIStrategyMappingTests, LawsCapitalsGreatPowersAndSocietalValuesAddUp)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "laws = { law_autocracy = 10 law_serfdom = 5 law_nonsense = 100 }\n";
	input << "capital = { STATE_TEST_LAND1 = 7 STATE_TEST_LAND2 = 1000 }\n";
	input << "gp = 20 not_gp = 300\n";
	input << "values = { belligerent = 40 humanist = 1000 }\n";
	const mappers::AIStrategyMapping mapping(input);

	// 10 + 5 + 7 + 20 + 40
	EXPECT_EQ(82,
		 mapping.matchStrategy(prepCountry("great_power_rank = 3 government = { societal_values = { belligerent_vs_conciliatory = -50 } }"), clayManager));
	// 10 + 5 + 7 + 300, a minor, and conciliatory at that.
	EXPECT_EQ(322,
		 mapping.matchStrategy(prepCountry("great_power_rank = 30 government = { societal_values = { belligerent_vs_conciliatory = 50 } }"), clayManager));
}

TEST(Mappers_AIStrategyMappingTests, EmperorsAddUpToo)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "hremperor = 100 cemperor = 50\n";
	const mappers::AIStrategyMapping mapping(input);

	const auto bohemia = prepCountry("");
	bohemia.getSourceCountry()->setHREmperor();
	const auto yuan = prepCountry("");
	yuan.getSourceCountry()->setCelestialEmperor();
	const auto nobody = prepCountry("");

	EXPECT_EQ(100, mapping.matchStrategy(bohemia, clayManager));
	EXPECT_EQ(50, mapping.matchStrategy(yuan, clayManager));
	EXPECT_EQ(0, mapping.matchStrategy(nobody, clayManager));
}

TEST(Mappers_AIStrategyMappingTests, CapitalCountsOnceEvenInSeveralRegions)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "capital = { STATE_TEST_LAND1 = 7 region_a = 1000 }\n";
	const mappers::AIStrategyMapping mapping(input);

	// STATE_TEST_LAND1 lies in region_a too, but the first region in key order holding it is all that counts.
	EXPECT_EQ(7, mapping.matchStrategy(prepCountry(""), clayManager));
}

TEST(Mappers_AIStrategyMappingTests, CountryWithoutCapitalScoresNoCapitalRegions)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "capital = { STATE_TEST_LAND1 = 7 region_a = 1000 }\n";
	const mappers::AIStrategyMapping mapping(input);
	auto country = prepCountry("");
	auto data = country.getProcessedData();
	data.capitalStateName.clear();
	country.setProcessedData(data);

	EXPECT_EQ(0, mapping.matchStrategy(country, clayManager));
}

TEST(Mappers_AIStrategyMappingTests, CountryWithoutEU5SourceScoresOnlyLawsAndCapital)
{
	const auto clayManager = prepClayManager();
	std::stringstream input;
	input << "laws = { law_autocracy = 10 }\n";
	input << "capital = { STATE_TEST_LAND1 = 7 }\n";
	input << "gp = 20 not_gp = 300 hremperor = 100 cemperor = 50\n";
	input << "values = { belligerent = 40 }\n";
	const mappers::AIStrategyMapping mapping(input);
	auto country = prepCountry("");
	country.setSourceCountry(nullptr);

	EXPECT_EQ(17, mapping.matchStrategy(country, clayManager));
}
