#include "ClayManager/State/Province.h"
#include "ClayManager/State/SourceProvinceData.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "EconomyManager/EconomyManager.h"
#include "Loaders/BuildingLoader/BuildingLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
// A tiny Vic3: an administration and barracks the treasury pays for, a food industry that pays its own way, a port.
// Clerks and soldiers earn 1.5 laborer wages. econ_defines: 2 GBP of taxes per 1000 people, 400 GBP for 10 000 laborers.
// So a level of administration (500 clerks) costs 500 / 10000 x 1.5 x 400 = 30 a week, a level of barracks (1000 soldiers) 60.
const auto modFS = commonItems::ModFilesystem("TestFiles/economyinstallation/game", {});

std::map<std::string, V3::Building> loadTestBuildings()
{
	V3::BuildingLoader buildingLoader;
	buildingLoader.loadBuildings(modFS);
	return buildingLoader.getBuildings();
}

std::shared_ptr<V3::SubState> makeSubState(const std::string& stateName, const int population)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName(stateName);
	const auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{});
	V3::SubStatePops pops;
	pops.addPop(V3::Pop("swedish", "catholic", "peasants", population));
	subState->setSubStatePops(pops);
	return subState;
}

std::shared_ptr<V3::Country> makeCountry(const std::string& tag, const std::vector<std::shared_ptr<V3::SubState>>& subStates)
{
	const auto country = std::make_shared<V3::Country>();
	country->setTag(tag);
	country->setSourceCountry(std::make_shared<EU5::Country>(tag, 1));
	for (const auto& subState: subStates)
	{
		country->addSubState(subState);
		subState->setOwner(country);
	}
	return country;
}

std::shared_ptr<V3::Building> addBuilding(const std::shared_ptr<V3::SubState>& subState,
	 const std::map<std::string, V3::Building>& templates,
	 const std::string& name,
	 const int level)
{
	const auto building = std::make_shared<V3::Building>(templates.at(name));
	building->setLevel(level);
	subState->addBuilding(building);
	return building;
}

V3::EconomyManager prepEconomy(const std::map<std::string, std::shared_ptr<V3::Country>>& countries)
{
	V3::EconomyManager economyManager;
	economyManager.loadMappersAndConfigs(modFS, "TestFiles/economytest");
	economyManager.loadCentralizedStates(countries);
	return economyManager;
}
} // namespace

TEST(V3World_EconomyManagerTests, workforceCapIsAShareOfWorkingAdults)
{
	// 100k people, a quarter of them working adults, 65% of those ours to hire.
	EXPECT_DOUBLE_EQ(16250, V3::EconomyManager::calcWorkforceCap(100000, 0.25, 0.65));
	EXPECT_DOUBLE_EQ(0, V3::EconomyManager::calcWorkforceCap(0, 0.25, 0.65));
	EXPECT_DOUBLE_EQ(0, V3::EconomyManager::calcWorkforceCap(-500, 0.25, 0.65)); // garbage in, nobody to hire out.
}

TEST(V3World_EconomyManagerTests, wealthTierFollowsStartingWealthEffect)
{
	V3::Country country;
	EXPECT_EQ(0, V3::EconomyManager::getWealthTier(country)); // nothing at all is as low as it gets.

	V3::ProcessedData data;
	data.populationEffects.emplace("effect_starting_pop_wealth_medium");
	country.setProcessedData(data);
	EXPECT_EQ(1, V3::EconomyManager::getWealthTier(country));

	data.populationEffects = {"effect_starting_pop_literacy_baseline", "effect_starting_pop_wealth_very_high"};
	country.setProcessedData(data);
	EXPECT_EQ(3, V3::EconomyManager::getWealthTier(country));
}

TEST(V3World_EconomyManagerTests, budgetTaxesPeopleAndPaysOnlyForGovernmentFundedBuildings)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 100000);
	const auto colony = makeSubState("STATE_COLONY", 50000);
	colony->setIncorporated(false); // half the taxes.
	const auto country = makeCountry("AAA", {home, colony});
	addBuilding(home, templates, "building_government_administration", 2);
	addBuilding(home, templates, "building_food_industry", 5); // pays its own way.
	const auto economyManager = prepEconomy({{"AAA", country}});

	const auto budget = economyManager.projectBudget(*country);

	EXPECT_DOUBLE_EQ(250, budget.income);	// 100 x 2 + 50 x 2 x 0.5
	EXPECT_DOUBLE_EQ(60, budget.expenses); // 2 levels of administration at 30.
	EXPECT_DOUBLE_EQ(190, budget.getBalance());
}

TEST(V3World_EconomyManagerTests, wealthyCountriesTaxAndPayMore)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 100000);
	const auto country = makeCountry("AAA", {home});
	addBuilding(home, templates, "building_government_administration", 2);
	V3::ProcessedData data;
	data.populationEffects.emplace("effect_starting_pop_wealth_high"); // two steps of 25% above low.
	country->setProcessedData(data);
	const auto economyManager = prepEconomy({{"AAA", country}});

	const auto budget = economyManager.projectBudget(*country);

	EXPECT_DOUBLE_EQ(300, budget.income);
	EXPECT_DOUBLE_EQ(90, budget.expenses);
}

TEST(V3World_EconomyManagerTests, treasuryCutsArmyBeforeAdministration)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 50000); // 100 income, 90 after the 10% margin.
	const auto country = makeCountry("AAA", {home});
	const auto barracks = addBuilding(home, templates, "building_barrack", 3);						// 180
	const auto admin = addBuilding(home, templates, "building_government_administration", 2); // 60
	const auto factory = addBuilding(home, templates, "building_food_industry", 4);
	const auto economyManager = prepEconomy({{"AAA", country}});

	economyManager.balanceTreasuries();

	EXPECT_EQ(0, barracks->getLevel()); // 240 -> 180 -> 120 -> 60.
	EXPECT_EQ(2, admin->getLevel());
	EXPECT_EQ(4, factory->getLevel()); // never the treasury's problem.
	EXPECT_LE(economyManager.projectBudget(*country).expenses, 90);
}

TEST(V3World_EconomyManagerTests, treasuryCutsAdministrationWhenArmyIsNotEnough)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 50000);
	const auto country = makeCountry("AAA", {home});
	const auto barracks = addBuilding(home, templates, "building_barrack", 1);						// 60
	const auto admin = addBuilding(home, templates, "building_government_administration", 4); // 120
	const auto economyManager = prepEconomy({{"AAA", country}});

	std::stringstream log;
	std::streambuf* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	economyManager.balanceTreasuries();
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(0, barracks->getLevel());
	EXPECT_EQ(3, admin->getLevel()); // 180 -> 120 -> 90, and 90 is allowed.
	EXPECT_THAT(log.str(), testing::HasSubstr("<> Cut 2 government levels in 1 countries, 0 still projecting a deficit."));
}

TEST(V3World_EconomyManagerTests, solventTreasuriesAreLeftAlone)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 1000000); // 2000 income.
	const auto country = makeCountry("AAA", {home});
	const auto barracks = addBuilding(home, templates, "building_barrack", 10);
	const auto economyManager = prepEconomy({{"AAA", country}});

	economyManager.balanceTreasuries();

	EXPECT_EQ(10, barracks->getLevel());
}

TEST(V3World_EconomyManagerTests, productionMethodsAreTheMostBasicTheCountryMayRun)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 100000);
	const auto guilds = makeCountry("AAA", {home});
	const auto guildFactory = addBuilding(home, templates, "building_food_industry", 1);
	V3::ProcessedData data;
	data.laws = {"law_traditionalism"};
	data.techs = {"canning"}; // could run canneries. Doesn't, they want people and inputs nobody planned for.
	guilds->setProcessedData(data);

	const auto otherHome = makeSubState("STATE_OTHER", 100000);
	const auto capitalists = makeCountry("BBB", {otherHome});
	const auto capitalistFactory = addBuilding(otherHome, templates, "building_food_industry", 1);
	data.laws = {"law_laissez_faire"};
	capitalists->setProcessedData(data);

	const auto economyManager = prepEconomy({{"AAA", guilds}, {"BBB", capitalists}});
	economyManager.setPMs();

	EXPECT_THAT(guildFactory->getPMs(), testing::UnorderedElementsAre("pm_bakery", "pm_merchant_guilds_food"));
	EXPECT_THAT(capitalistFactory->getPMs(), testing::UnorderedElementsAre("pm_bakery", "pm_privately_owned_food"));
}

TEST(V3World_EconomyManagerTests, administrationRunsTheMostProductivePMItHasTechFor)
{
	const auto templates = loadTestBuildings();
	const auto home = makeSubState("STATE_HOME", 100000);
	const auto backwards = makeCountry("AAA", {home});
	const auto oldAdmin = addBuilding(home, templates, "building_government_administration", 1);

	const auto otherHome = makeSubState("STATE_OTHER", 100000);
	const auto modern = makeCountry("BBB", {otherHome});
	const auto newAdmin = addBuilding(otherHome, templates, "building_government_administration", 1);
	V3::ProcessedData data;
	data.techs = {"centralization"};
	modern->setProcessedData(data);

	const auto economyManager = prepEconomy({{"AAA", backwards}, {"BBB", modern}});
	economyManager.setPMs();

	EXPECT_THAT(oldAdmin->getPMs(), testing::UnorderedElementsAre("pm_simple_organization"));
	EXPECT_THAT(newAdmin->getPMs(), testing::UnorderedElementsAre("pm_horizontal_drawer_cabinets"));

	// 1000 clerks at 1.5 wages = 60, and 5 paper at 30 = 150.
	EXPECT_DOUBLE_EQ(210, economyManager.projectBudget(*modern).expenses);
}

TEST(V3World_EconomyManagerTests, countriesWithoutPeopleOrSourceAreNotCentralized)
{
	const auto empty = makeCountry("AAA", {makeSubState("STATE_HOME", 0)});
	const auto vanilla = std::make_shared<V3::Country>(); // no EU5 country behind it.
	vanilla->setTag("BBB");
	const auto decentralized = makeCountry("CCC", {makeSubState("STATE_OTHER", 1000)});
	V3::ProcessedData data;
	data.type = "decentralized";
	decentralized->setProcessedData(data);
	const auto real = makeCountry("DDD", {makeSubState("STATE_REAL", 1000)});

	const auto economyManager = prepEconomy({{"AAA", empty}, {"BBB", vanilla}, {"CCC", decentralized}, {"DDD", real}});

	ASSERT_EQ(1, economyManager.getCentralizedCountries().size());
	EXPECT_EQ("DDD", economyManager.getCentralizedCountries()[0]->getTag());
}

namespace
{
// A state whose EU5 locations held this many levels of schools.
std::shared_ptr<V3::SubState> makeSchoolState(const std::string& stateName, const int schoolLevels)
{
	const auto subState = makeSubState(stateName, 100000);
	V3::SourceProvinceData data;
	data.buildingLevels.emplace("university", schoolLevels);
	subState->setSourceProvinceData({{data, 1.0}});
	return subState;
}

int universityLevels(const std::shared_ptr<V3::SubState>& subState)
{
	int levels = 0;
	for (const auto& building: subState->getBuildings())
		if (building->getName() == "building_university")
			levels += building->getLevel();
	return levels;
}
} // namespace

TEST(V3World_EconomyManagerTests, universitiesAreFoundedWhereEU5KeptItsSchools)
{
	const auto templates = loadTestBuildings();
	const auto oxford = makeSchoolState("STATE_OXFORD", 7);	 // 7 levels of schools, 2 per university: 3, the most a state gets.
	const auto bologna = makeSchoolState("STATE_BOLOGNA", 2); // 1.
	const auto village = makeSchoolState("STATE_VILLAGE", 1); // Half a university is no university.
	const auto nowhere = makeSchoolState("STATE_NOWHERE", 0); // No schools at all.
	const auto country = makeCountry("AAA", {oxford, bologna, village, nowhere});
	country->setTreasuryHeadroom(1000);
	const auto economyManager = prepEconomy({{"AAA", country}});

	economyManager.foundUniversities(*country, templates, {});

	EXPECT_EQ(3, universityLevels(oxford));
	EXPECT_EQ(1, universityLevels(bologna));
	EXPECT_EQ(0, universityLevels(village));
	EXPECT_EQ(0, universityLevels(nowhere));
}

TEST(V3World_EconomyManagerTests, universitiesAreFoundedOnlyWhileTheTreasuryCanPayThem)
{
	auto templates = loadTestBuildings();
	templates.at("building_university").setUpkeepPerLevel(10);
	const auto oxford = makeSchoolState("STATE_OXFORD", 6);	 // wants 3.
	const auto bologna = makeSchoolState("STATE_BOLOGNA", 4); // wants 2.
	const auto country = makeCountry("AAA", {oxford, bologna});
	country->setTreasuryHeadroom(35); // pays for 3 levels.
	const auto economyManager = prepEconomy({{"AAA", country}});

	economyManager.foundUniversities(*country, templates, {});

	EXPECT_EQ(3, universityLevels(oxford)); // the best schools first.
	EXPECT_EQ(0, universityLevels(bologna));
	EXPECT_DOUBLE_EQ(5, country->getTreasuryHeadroom());
}

namespace
{
// Who owns how many levels of a building, as type, owner tag, state where they sit and levels.
std::vector<std::tuple<std::string, std::string, std::string, int>> owners(const std::shared_ptr<V3::Building>& building)
{
	std::vector<std::tuple<std::string, std::string, std::string, int>> result;
	for (const auto& shareholder: building->getShareholders())
		result.emplace_back(shareholder.type, shareholder.tag, shareholder.state, shareholder.level);
	return result;
}
} // namespace

TEST(V3World_EconomyManagerTests, capitalInvestorsInTheCapitalAreOneInvestor)
{
	// Food industry is owned half locally, half by financial districts, and half of those sit in the capital (economytest ownership.txt).
	const auto templates = loadTestBuildings();
	const auto capital = makeSubState("STATE_CAPITAL", 1000);
	const auto province = makeSubState("STATE_PROVINCE", 1000);
	const auto capitalFactory = addBuilding(capital, templates, "building_food_industry", 4);
	const auto provinceFactory = addBuilding(province, templates, "building_food_industry", 4);
	const auto country = makeCountry("AAA", {capital, province});
	V3::ProcessedData data;
	data.capitalStateName = "STATE_CAPITAL";
	country->setProcessedData(data);
	const auto economyManager = prepEconomy({{"AAA", country}});

	economyManager.investCapital({{"AAA", country}});

	// A factory in the capital has no one to send to the capital: its financial district owns its 2 levels as one investor, not as 1 local and 1 capital.
	EXPECT_THAT(owners(capitalFactory),
		 testing::UnorderedElementsAre(std::make_tuple("building_financial_district", "AAA", "STATE_CAPITAL", 2),
			  std::make_tuple("local", "AAA", "STATE_CAPITAL", 2)));
	// Elsewhere half of the financial district's levels still go to the capital.
	EXPECT_THAT(owners(provinceFactory),
		 testing::UnorderedElementsAre(std::make_tuple("building_financial_district", "AAA", "STATE_PROVINCE", 1),
			  std::make_tuple("building_financial_district", "AAA", "STATE_CAPITAL", 1),
			  std::make_tuple("local", "AAA", "STATE_PROVINCE", 2)));
}
