#include "ClayManager/ClayManager.h"
#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CommonFunctions.h"
#include "CountryManager/EU5Country.h"
#include "CountryTierMapper/CountryTierMapper.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "EconomyManager/Building/Building.h"
#include "Loaders/DefinesLoader/Vic3DefinesLoader.h"
#include "Loaders/LawLoader/LawLoader.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "Loaders/TechLoader/TechLoader.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

// Everything convertFromEU5Country asks of the rest of the world. EU5 knows culture1-3 and catholic/protestant, and we map
// culture3 to vic3culture and protestant to vic3protestant. Everything else passes through as itself.
struct EU5Conversion
{
	V3::ClayManager clayManager;
	EU5::CultureLoader cultureLoader;
	EU5::ReligionLoader religionLoader;
	mappers::CultureMapper cultureMapper;
	mappers::ReligionMapper religionMapper;
	mappers::CountryTierMapper tierMapper;
	mappers::IdeaEffectsMapper ideaEffectsMapper;
};

EU5Conversion prepConversion()
{
	EU5Conversion conversion;
	conversion.clayManager.initializeVanillaStates(modFS);
	conversion.clayManager.initializeSuperRegions(modFS);
	conversion.clayManager.loadStatesIntoSuperRegions();

	const commonItems::Color::Factory colorFactory;
	std::stringstream cultures("culture1 = {} culture2 = {} culture3 = {}");
	conversion.cultureLoader.loadCultures(cultures, colorFactory);
	std::stringstream religions("catholic = {} protestant = {}");
	conversion.religionLoader.loadReligions(religions, colorFactory);

	std::stringstream cultureRules("link = { vic3 = vic3culture eu5 = culture3 }");
	conversion.cultureMapper.loadMappingRules(cultureRules);
	conversion.cultureMapper.expandCulturalMappings(conversion.clayManager, conversion.cultureLoader, conversion.religionLoader);
	std::stringstream religionRules("link = { vic3 = vic3protestant eu5 = protestant }");
	conversion.religionMapper.loadMappingRules(religionRules);
	conversion.religionMapper.expandReligionMappings(conversion.religionLoader.getAllReligions());

	std::stringstream tiers("city_state = { size_provinces = 1 } kingdom = { rank = rank_kingdom }");
	conversion.tierMapper.loadMappingRules(tiers);
	return conversion;
}

void convert(V3::Country& country, EU5Conversion& conversion)
{
	country.convertFromEU5Country(conversion.clayManager,
		 conversion.cultureMapper,
		 conversion.religionMapper,
		 conversion.cultureLoader,
		 conversion.religionLoader,
		 conversion.ideaEffectsMapper,
		 conversion.tierMapper);
}

void convertDownTiered(V3::Country& country, EU5Conversion& conversion)
{
	country.convertFromEU5Country(conversion.clayManager,
		 conversion.cultureMapper,
		 conversion.religionMapper,
		 conversion.cultureLoader,
		 conversion.religionLoader,
		 conversion.ideaEffectsMapper,
		 conversion.tierMapper,
		 true);
}

std::shared_ptr<V3::SubState> makeSubState(const std::string& stateName, const std::vector<V3::Demographic>& demographics, const bool capital = false)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName(stateName);
	auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{});
	subState->setDemographics(demographics);
	if (capital)
		subState->setCapital();
	return subState;
}

V3::Demographic people(const std::string& culture, const std::string& religion, const double size)
{
	return V3::Demographic{culture, religion, size, size, size};
}

std::shared_ptr<EU5::Country> prepEU5Country(const std::string& tag, const std::string& script)
{
	std::stringstream input(script);
	auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	eu5Country->setTag(tag);
	return eu5Country;
}
} // namespace


TEST(V3World_CountryTests, DefaultsDefaultToDefaults)
{
	const V3::Country country;
	EXPECT_TRUE(country.getTag().empty());
	EXPECT_FALSE(country.getVanillaData());
	EXPECT_TRUE(country.getSubStates().empty());
	EXPECT_FALSE(country.getSourceCountry());
}

TEST(V3World_CountryTests, VanillaDataSpawnsEmptyWhenInitializedFromStream)
{
	std::stringstream input;
	V3::Country country;
	country.initializeCountry(input);

	ASSERT_TRUE(country.getVanillaData());
	EXPECT_TRUE(country.getVanillaData()->type.empty());
	EXPECT_TRUE(country.getVanillaData()->tier.empty());
	EXPECT_TRUE(country.getVanillaData()->cultures.empty());
	EXPECT_TRUE(country.getVanillaData()->religion.empty());
	EXPECT_TRUE(country.getVanillaData()->capitalStateName.empty());
	EXPECT_EQ(std::nullopt, country.getVanillaData()->color);
	EXPECT_FALSE(country.getVanillaData()->is_named_from_capital);
}

TEST(V3World_CountryTests, CountryCanBeInitializedViaVanillaData)
{
	std::stringstream input;
	input << "country_type = recognized\n ";
	input << "tier = empire\n ";
	input << "cultures = { cul1 cul2 }\n ";
	input << "religion = protestant\n ";
	input << "capital = STATE_TEST_1\n ";
	input << "color = {147 130 110}\n ";
	input << "is_named_from_capital = yes\n ";
	V3::Country country;
	country.initializeCountry(input);

	EXPECT_EQ("recognized", country.getVanillaData()->type);
	EXPECT_EQ("empire", country.getVanillaData()->tier);
	EXPECT_THAT(country.getVanillaData()->cultures, testing::UnorderedElementsAre("cul1", "cul2"));
	EXPECT_EQ("protestant", country.getVanillaData()->religion);
	EXPECT_EQ("STATE_TEST_1", country.getVanillaData()->capitalStateName);
	EXPECT_EQ(commonItems::Color(std::array{147, 130, 110}), country.getVanillaData()->color);
	EXPECT_TRUE(country.getVanillaData()->is_named_from_capital);
}

TEST(V3World_CountryTests, CountryTagCanBeSetAndGet)
{
	V3::Country country;
	country.setTag("TAG");
	EXPECT_EQ("TAG", country.getTag());
}

TEST(V3World_CountryTests, AbsentLocalizationsDefaultToTag)
{
	const auto srcCountry = std::make_shared<EU5::Country>("TAG", 1);

	V3::Country country;
	country.setTag("GAT");
	country.setSourceCountry(srcCountry);

	EXPECT_EQ("GAT", country.getName("english"));
	EXPECT_EQ("GAT_ADJ", country.getAdjective("english"));
}

TEST(V3World_CountryTests, CountryCanSpeedCopyVanillaData)
{
	std::stringstream input;
	input << "country_type = recognized\n ";
	input << "tier = empire\n ";
	input << "cultures = { cul1 cul2 }\n ";
	input << "religion = protestant\n ";
	input << "capital = STATE_TEST_1\n ";
	input << "color = {147 130 110}\n ";
	input << "is_named_from_capital = yes\n ";
	V3::Country country;
	country.setTag("AAA");
	country.initializeCountry(input);

	V3::LocalizationLoader locLoader;
	std::stringstream locInput;
	locInput << commonItems::utf8BOM << "l_english:\n";
	locInput << " AAA: \"The country\"\n";
	locInput << " AAA_ADJ: \"The adjective\"\n";
	locLoader.scrapeStream(locInput, "english");

	country.copyVanillaData(locLoader);

	EXPECT_EQ("recognized", country.getProcessedData().type);
	EXPECT_EQ("empire", country.getProcessedData().tier);
	EXPECT_THAT(country.getProcessedData().cultures, testing::UnorderedElementsAre("cul1", "cul2"));
	EXPECT_EQ("protestant", country.getProcessedData().religion);
	EXPECT_EQ("STATE_TEST_1", country.getProcessedData().capitalStateName);
	EXPECT_EQ(commonItems::Color(std::array{147, 130, 110}), country.getProcessedData().color);
	EXPECT_TRUE(country.getProcessedData().is_named_from_capital);
	EXPECT_EQ("The country", country.getProcessedData().namesByLanguage.at("english"));
	EXPECT_EQ("The adjective", country.getProcessedData().adjectivesByLanguage.at("english"));
}

TEST(V3World_CountryTests, CountryWontSpeedCopyMissingVanillaData)
{
	V3::Country country;

	country.copyVanillaData(V3::LocalizationLoader());

	EXPECT_TRUE(country.getProcessedData().type.empty());
	EXPECT_TRUE(country.getProcessedData().tier.empty());
	EXPECT_TRUE(country.getProcessedData().cultures.empty());
	EXPECT_TRUE(country.getProcessedData().religion.empty());
	EXPECT_TRUE(country.getProcessedData().capitalStateName.empty());
	EXPECT_FALSE(country.getProcessedData().color);
	EXPECT_FALSE(country.getProcessedData().is_named_from_capital);
}

TEST(V3World_CountryTests, PopCounterSumsSubStatePop)
{
	V3::Country country;
	std::vector<std::shared_ptr<V3::SubState>> substates;

	EXPECT_EQ(0, country.getPopCount());
	EXPECT_EQ(0, V3::Country::getPopCount(substates));

	auto sub0 = std::make_shared<V3::SubState>();
	auto sub1 = std::make_shared<V3::SubState>();

	V3::Pop pop0, pop1;
	pop0.setSize(1000);
	pop1.setSize(500);

	sub0->addPop(pop0);
	sub1->addPop(pop1);

	substates.push_back(sub0);
	substates.push_back(sub1);

	EXPECT_EQ(0, country.getPopCount());
	EXPECT_EQ(1500, V3::Country::getPopCount(substates));

	country.addSubState(sub0);
	country.addSubState(sub1);

	EXPECT_EQ(1500, country.getPopCount());
}

TEST(V3World_CountryTests, CultureBreakdownSumsSubStateCultures)
{
	V3::Country country;
	std::vector<std::shared_ptr<V3::SubState>> substates;

	EXPECT_EQ(0, country.getPopCount());
	EXPECT_EQ(0, V3::Country::getPopCount(substates));

	auto sub0 = std::make_shared<V3::SubState>();
	auto sub1 = std::make_shared<V3::SubState>();

	V3::Pop pop0("english", "", "", 1000);
	V3::Pop pop1("german", "", "", 500);
	V3::Pop pop2("english", "", "", 500);

	sub0->addPop(pop0);
	sub1->addPop(pop1);
	sub1->addPop(pop2);

	substates.push_back(sub0);
	substates.push_back(sub1);

	country.addSubState(sub0);
	country.addSubState(sub1);

	EXPECT_THAT(country.getCultureBreakdown(), testing::UnorderedElementsAre(testing::Pair("english", 0.75), testing::Pair("german", 0.25)));
}

TEST(V3World_CountryTests, InfrastructureFromCountryTech)
{
	V3::Country country;

	V3::TechLoader techLoader;
	techLoader.loadTechs(modFS);

	V3::ProcessedData data;
	data.techs.emplace("tech_1"); // Mult 20%, Max of 40
	data.techs.emplace("tech_2"); // Mult 5%, Max of 10
	data.techs.emplace("tech_4"); // No effect

	country.setProcessedData(data);

	EXPECT_EQ(50, country.getTechInfraCap(techLoader.getTechs()));
	EXPECT_DOUBLE_EQ(0.25, country.getTechInfraMult(techLoader.getTechs()));
}

TEST(V3World_CountryTests, GetGovernmentBuildingMaxCapacities)
{
	V3::Country country;

	V3::LawLoader lawLoader;
	lawLoader.loadLaws(modFS);

	V3::TechLoader techLoader;
	techLoader.loadTechs(modFS);


	V3::ProcessedData data;
	data.laws.emplace("law_2");	// None
	data.laws.emplace("law_3");	// 70 Barracks
	data.laws.emplace("law_4");	// 30 Barracks
	data.techs.emplace("tech_2"); // 15 Bases, 2 Ports
	data.techs.emplace("tech_3"); // None
	data.techs.emplace("tech_4"); // 10 Bases, 4 Ports

	country.setProcessedData(data);

	EXPECT_EQ(100, country.getGovBuildingMax("building_barracks", lawLoader.getLaws(), techLoader.getTechs()));
	EXPECT_EQ(25, country.getGovBuildingMax("building_naval_base", lawLoader.getLaws(), techLoader.getTechs()));
	EXPECT_EQ(6, country.getGovBuildingMax("building_port", lawLoader.getLaws(), techLoader.getTechs()));
}

TEST(V3World_CountryTests, HasAnyOfLawUnlockingIsTrueIfAnyOfLawsArePresent)
{
	V3::Country country;

	V3::ProcessedData data;
	data.laws.emplace("law_2");
	data.laws.emplace("law_3");
	data.laws.emplace("law_4");

	country.setProcessedData(data);

	EXPECT_TRUE(country.hasAnyOfLawUnlocking({"law_2"}));
	EXPECT_TRUE(country.hasAnyOfLawUnlocking({"law_1", "law_2"}));
	EXPECT_TRUE(country.hasAnyOfLawUnlocking({"law_2", "law_3"}));
}

TEST(V3World_CountryTests, HasAnyOfLawUnlockingIsTrueIfLawsAreEmpty)
{
	V3::Country country;

	V3::ProcessedData data;
	data.laws.emplace("law_2");
	data.laws.emplace("law_3");
	data.laws.emplace("law_4");

	country.setProcessedData(data);

	EXPECT_TRUE(country.hasAnyOfLawUnlocking({}));
}

TEST(V3World_CountryTests, HasAnyOfLawUnlockingFalseIfNoneOfLawsPresent)
{
	V3::Country country;

	V3::ProcessedData data;
	data.laws.emplace("law_2");
	data.laws.emplace("law_3");
	data.laws.emplace("law_4");

	country.setProcessedData(data);

	EXPECT_FALSE(country.hasAnyOfLawUnlocking({"law_1"}));
	EXPECT_FALSE(country.hasAnyOfLawUnlocking({"law_1", "law_5"}));
}

TEST(V3World_CountryTests, HasAnyOfLawBlockingTrueIfAnyOfLawsArePresent)
{
	V3::Country country;

	V3::ProcessedData data;
	data.laws.emplace("law_2");
	data.laws.emplace("law_3");
	data.laws.emplace("law_4");

	country.setProcessedData(data);

	EXPECT_TRUE(country.hasAnyOfLawBlocking({"law_2"}));
	EXPECT_TRUE(country.hasAnyOfLawBlocking({"law_1", "law_2"}));
	EXPECT_TRUE(country.hasAnyOfLawBlocking({"law_2", "law_3"}));
}

TEST(V3World_CountryTests, HasAnyOfLawBlockingFalseIfLawsAreEmpty)
{
	V3::Country country;

	V3::ProcessedData data;

	country.setProcessedData(data);

	EXPECT_FALSE(country.hasAnyOfLawBlocking({}));
}

TEST(V3World_CountryTests, HasAnyOfLawBlockingFalseIfNoneOfLawsPresent)
{
	V3::Country country;

	V3::ProcessedData data;
	data.laws.emplace("law_2");
	data.laws.emplace("law_3");
	data.laws.emplace("law_4");

	country.setProcessedData(data);

	EXPECT_FALSE(country.hasAnyOfLawBlocking({"law_1"}));
	EXPECT_FALSE(country.hasAnyOfLawBlocking({"law_1", "law_5"}));
}

TEST(V3World_CountryTests, GetCultureBreakdownReturnsPopulationFractions)
{
	V3::Country country;

	std::shared_ptr<V3::SubState> subState = std::make_shared<V3::SubState>();
	subState->addPop(V3::Pop("german", "no_religion", "", 650));
	subState->addPop(V3::Pop("khmer", "crusader_kings_two", "", 250));

	std::shared_ptr<V3::SubState> subState2 = std::make_shared<V3::SubState>();
	subState2->addPop(V3::Pop("english", "no_religion", "", 100));

	country.addSubState(subState);
	country.addSubState(subState2);

	EXPECT_THAT(country.getCultureBreakdown(),
		 testing::UnorderedElementsAre(testing::Pair("german", 0.65), testing::Pair("khmer", 0.25), testing::Pair("english", 0.1)));
}

TEST(V3World_CountryTests, GetJobBreakdownReturnsPopTypeFractions)
{
	V3::Country country;

	std::shared_ptr<V3::SubState> subState = std::make_shared<V3::SubState>();
	subState->addJob("peasants", 500);
	subState->addJob("machinists", 400);
	subState->addPop(V3::Pop("german", "no_religion", "", 650));
	subState->addPop(V3::Pop("khmer", "crusader_kings_two", "", 250));


	std::shared_ptr<V3::SubState> subState2 = std::make_shared<V3::SubState>();
	subState2->addJob("laborers", 100);
	subState2->addPop(V3::Pop("english", "no_religion", "", 100));

	country.addSubState(subState);
	country.addSubState(subState2);

	EXPECT_THAT(country.getJobBreakdown(),
		 testing::UnorderedElementsAre(testing::Pair("peasants", 0.5), testing::Pair("machinists", 0.4), testing::Pair("laborers", 0.1)));
}
TEST(V3World_CountryTests, JobBreakdownOfEmptyCountryIsSafe)
{
	V3::Country country;

	const auto subState = std::make_shared<V3::SubState>();
	subState->addJob("peasants", 500); // jobs without people.
	country.addSubState(subState);

	EXPECT_THAT(country.getJobBreakdown(), testing::UnorderedElementsAre(testing::Pair("peasants", 500)));
}

TEST(V3World_CountryTests, DecentralizedCountryCanBeGenerated)
{
	V3::Country country;
	country.setTag("X01");
	V3::ProcessedData data;
	data.cultures.emplace("swedish");
	data.type = "decentralized";
	country.setProcessedData(data);
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_TEST");
	country.addSubState(std::make_shared<V3::SubState>(state, V3::ProvinceMap{}));

	country.generateDecentralizedData(V3::LocalizationLoader(), EU5::EU5LocalizationLoader());

	EXPECT_EQ("Swedish Federation", country.getName("english")); // culture name, capitalized, with a suffix seeded from the culture.
	EXPECT_EQ("swedish", country.getAdjective("english"));
	EXPECT_EQ("principality", country.getProcessedData().tier);
	EXPECT_EQ("STATE_TEST", country.getProcessedData().capitalStateName);
	EXPECT_TRUE(country.getProcessedData().color);
	EXPECT_TRUE(country.hasLaw("law_debt_slavery"));
}

TEST(V3World_CountryTests, DecentralizedCountryOfAnUnmappedEU5CultureGoesByItsEU5Name)
{
	// A culture no mapping rule caught keeps its EU5 key, and only EU5's localizations know what it's called.
	V3::Country country;
	country.setTag("X01");
	V3::ProcessedData data;
	data.cultures.emplace("yaqui_culture");
	data.type = "decentralized";
	country.setProcessedData(data);
	std::stringstream locInput;
	locInput << "l_english:\n";
	locInput << " yaqui_culture: \"Yaqui\"\n";
	EU5::EU5LocalizationLoader eu5LocLoader;
	eu5LocLoader.loadLocalizations(locInput);

	country.generateDecentralizedData(V3::LocalizationLoader(), eu5LocLoader);

	EXPECT_TRUE(country.getName("english").starts_with("Yaqui "));
	EXPECT_EQ("Yaqui", country.getAdjective("english"));
}

TEST(V3World_CountryTests, SecessionNationGoesByADeadCountrysNameColorAndRank)
{
	V3::Country country;
	country.setTag("X01");
	std::stringstream deadInput("country_rank_history = { { country_rank = rank_duchy } { country_rank = rank_kingdom } } color = rgb { 220 20 60 }");
	const auto poland = std::make_shared<EU5::Country>(deadInput, 12);
	poland->setTag("POL");
	poland->setLocalizationName("english", "Poland");
	poland->setLocalizationAdjective("english", "Polish");
	poland->setLocalizationName("french", "Pologne");
	mappers::CountryTierMapper countryTierMapper;
	std::stringstream tierInput("grand_principality = { rank = rank_kingdom size = 3 } kingdom = { rank = rank_kingdom }");
	countryTierMapper.loadMappingRules(tierInput);

	country.generateSecessionNationData(poland, countryTierMapper, 6, "Greater Poland", "polish", commonItems::Color(std::array{1, 2, 3}));

	EXPECT_EQ("Poland", country.getName("english"));
	EXPECT_EQ("Pologne", country.getName("french"));
	EXPECT_EQ("Polish", country.getAdjective("english"));
	EXPECT_EQ(commonItems::Color(std::array{220, 20, 60}), *country.getProcessedData().color);
	EXPECT_EQ("kingdom", country.getProcessedData().tier); // a kingdom of 6 states.
}

TEST(V3World_CountryTests, SecessionNationWithoutADeadCountryGoesByTheFallbacks)
{
	V3::Country country;
	country.setTag("X01");

	country.generateSecessionNationData(nullptr, mappers::CountryTierMapper(), 1, "Catalonia", "Catalan", commonItems::Color(std::array{1, 2, 3}));

	EXPECT_EQ("Catalonia", country.getName("english"));
	EXPECT_EQ("Catalan", country.getAdjective("english"));
	EXPECT_EQ(commonItems::Color(std::array{1, 2, 3}), *country.getProcessedData().color);
	EXPECT_EQ("principality", country.getProcessedData().tier);

	V3::Country colorless;
	colorless.setTag("X02");
	colorless.generateSecessionNationData(nullptr, mappers::CountryTierMapper(), 1, "Catalonia", "Catalan", std::nullopt);
	EXPECT_TRUE(colorless.getProcessedData().color); // painted ourselves, or the game would paint it black.
}

TEST(V3World_CountryTests, DecentralizedCountryWithoutCultureGetsNoName)
{
	V3::Country country;
	country.setTag("X01");

	country.generateDecentralizedData(V3::LocalizationLoader(), EU5::EU5LocalizationLoader());

	EXPECT_EQ("X01", country.getName("english"));
}

TEST(V3World_CountryTests, DecentralizedCountryWithUtf8TagAndCultureStaysSane)
{
	V3::Country country;
	country.setTag("\xC3\x89T"); // A modded tag with an E-acute in it.
	V3::ProcessedData data;
	data.cultures.emplace("\xC3\xA9lan"); // and a culture starting with an e-acute.
	data.type = "decentralized";
	country.setProcessedData(data);

	country.generateDecentralizedData(V3::LocalizationLoader(), EU5::EU5LocalizationLoader());

	ASSERT_TRUE(country.getProcessedData().color);
	for (const auto component: country.getProcessedData().color->getRgbComponents())
	{
		EXPECT_GE(component, 0);
		EXPECT_LE(component, 255);
	}
	EXPECT_THAT(country.getName("english"), testing::HasSubstr("lan ")); // we don't capitalize what we can't, but we don't blow up either.
}

TEST(V3World_CountryTests, LocalizationsAreAvailable)
{
	V3::Country country;
	country.setTag("GAT");
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Name1"}, {"albanian", "Name2"}};
	data.adjectivesByLanguage = {{"english", "Adj1"}, {"albanian", "Adj2"}};
	country.setProcessedData(data);

	EXPECT_EQ("Name1", country.getName("english"));
	EXPECT_EQ("Name2", country.getName("albanian"));
	EXPECT_EQ("Adj1", country.getAdjective("english"));
	EXPECT_EQ("Adj2", country.getAdjective("albanian"));
}

TEST(V3World_CountryTests, MissingLocalizationsDefaultToEnglish)
{
	V3::Country country;
	country.setTag("GAT");
	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Name1"}};
	data.adjectivesByLanguage = {{"english", "Adj1"}};
	country.setProcessedData(data);

	EXPECT_EQ("Name1", country.getName("alien"));
	EXPECT_EQ("Adj1", country.getAdjective("alien"));
}

TEST(V3World_CountryTests, TopPercentileStatesByPopPicksLargestIncorporatedStates)
{
	V3::Country country;
	const auto state = std::make_shared<V3::State>();
	for (const auto& [popSize, incorporated]: std::vector<std::pair<int, bool>>{{100, true}, {300, true}, {200, true}, {1000, false}})
	{
		const auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{});
		subState->setIncorporated(incorporated);
		subState->addPop(V3::Pop("culture", "religion", "", popSize));
		country.addSubState(subState);
	}

	const auto top = country.topPercentileStatesByPop(0.5); // half of 3 incorporated states, rounded down
	ASSERT_EQ(1, top.size());
	EXPECT_EQ(300, top[0]->getSubStatePops().getPopCount()); // the unincorporated thousand don't count.

	const auto minimum = country.topPercentileStatesByPop(0.0); // the largest is always returned.
	ASSERT_EQ(1, minimum.size());
	EXPECT_EQ(300, minimum[0]->getSubStatePops().getPopCount());

	const V3::Country emptyCountry;
	EXPECT_TRUE(emptyCountry.topPercentileStatesByPop(0.5).empty());
}

TEST(V3World_CountryTests, EU5CountryCanBeConverted)
{
	auto conversion = prepConversion();
	const auto eu5Country =
		 prepEU5Country("SWE", "color = rgb { 10 20 30 } country_rank_history = { { country_rank = rank_duchy } { country_rank = rank_kingdom } }");
	eu5Country->setPrimaryCulture("culture3");
	eu5Country->setReligion("protestant");
	eu5Country->setLocalizationName("english", "Sweden");
	eu5Country->setLocalizationName("german", "Schweden");
	eu5Country->setLocalizationAdjective("english", "Swedish");

	V3::Country country;
	country.setTag("SWE");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_1", {people("vic3culture", "vic3protestant", 10)}));
	country.addSubState(makeSubState("STATE_TEST_2", {people("vic3culture", "vic3protestant", 5)}, true)); // our capital

	convert(country, conversion);

	const auto& data = country.getProcessedData();
	EXPECT_EQ(commonItems::Color(std::array{10, 20, 30}), data.color); // no vanilla data, so EU5 colors.
	EXPECT_EQ("Sweden", country.getName("english"));
	EXPECT_EQ("Schweden", country.getName("german"));
	EXPECT_EQ("Sweden", country.getName("french")); // english stands in.
	EXPECT_EQ("Swedish", country.getAdjective("english"));
	EXPECT_EQ("STATE_TEST_2", data.capitalStateName);
	EXPECT_EQ("vic3protestant", data.religion);
	EXPECT_THAT(data.cultures, testing::UnorderedElementsAre("vic3culture"));
	EXPECT_EQ("kingdom", data.tier); // the last rank in history counts.
	EXPECT_TRUE(data.type.empty());	// westernization decides that, later.
	EXPECT_FALSE(data.is_named_from_capital);
	EXPECT_TRUE(data.effects.empty());
}

TEST(V3World_CountryTests, VanillaColorsBeatEU5OnesUnlessEU5Repainted)
{
	auto conversion = prepConversion();
	std::stringstream vanilla("color = { 147 130 110 }");

	V3::Country plain;
	plain.setTag("SWE");
	plain.initializeCountry(vanilla);
	plain.setSourceCountry(prepEU5Country("SWE", "color = rgb { 10 20 30 }"));
	convert(plain, conversion);

	std::stringstream vanilla2("color = { 147 130 110 }");
	V3::Country repainted;
	repainted.setTag("SWE");
	repainted.initializeCountry(vanilla2);
	const auto eu5Repainted = prepEU5Country("SWE", "color = rgb { 10 20 30 }");
	eu5Repainted->setCustomColor(); // the player picked this one.
	repainted.setSourceCountry(eu5Repainted);
	convert(repainted, conversion);

	EXPECT_EQ(commonItems::Color(std::array{147, 130, 110}), plain.getProcessedData().color);
	EXPECT_EQ(commonItems::Color(std::array{10, 20, 30}), repainted.getProcessedData().color);
}

TEST(V3World_CountryTests, ApostrophesAndQuotesInEU5NamesAreDefused)
{
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("KAU", "");
	eu5Country->setLocalizationName("english", "Kaua'i");
	eu5Country->setLocalizationAdjective("english", "\"Kauaian\"");

	V3::Country country;
	country.setTag("KAU");
	country.setSourceCountry(eu5Country);
	convert(country, conversion);

	EXPECT_EQ("Kaua`i", country.getName("english"));
	EXPECT_EQ("`Kauaian`", country.getAdjective("english"));
}

TEST(V3World_CountryTests, AcceptedCulturesAreIgnored)
{
	// Same as EU4ToVic3: EU5 accepted cultures mean nothing to Vic3, not even when a few of our people belong to them.
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("SWE", "");
	eu5Country->setPrimaryCulture("culture1");
	eu5Country->addAcceptedCulture("culture2"); // 30% of our people, not enough.
	eu5Country->addAcceptedCulture("culture3"); // nobody here.

	V3::Country country;
	country.setTag("SWE");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_1", {people("culture1", "catholic", 70), people("culture2", "catholic", 30)}));
	convert(country, conversion);

	EXPECT_THAT(country.getProcessedData().cultures, testing::UnorderedElementsAre("culture1"));
}

TEST(V3World_CountryTests, AnyCultureOfAtLeastAThirdOfOurPeopleIsPrimaryToo)
{
	// 35% and up of our people make a culture ours, accepted or not, as long as we hold 3 states or more. Dual primary cultures are rare in
	// Vic3, and should stay rare.
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("SWE", "");
	eu5Country->setPrimaryCulture("culture1");

	V3::Country country;
	country.setTag("SWE");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_1", {people("culture1", "catholic", 25), people("culture2", "catholic", 40)}));
	country.addSubState(makeSubState("STATE_TEST_2", {people("culture2", "catholic", 5), people("vic3culture", "catholic", 20)}));
	country.addSubState(makeSubState("STATE_TEST_3", {people("vic3culture", "catholic", 10)}));
	convert(country, conversion);

	// culture2 is 45%, vic3culture 30% and culture1 25%. culture1 is ours by EU5's word regardless.
	EXPECT_THAT(country.getProcessedData().cultures, testing::UnorderedElementsAre("culture1", "culture2"));
}

TEST(V3World_CountryTests, SmallCountriesKeepASingleCultureWhateverTheirPeopleSay)
{
	// Same people as above, only squeezed into 2 states. Two substates of one state count as one state.
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("SWE", "");
	eu5Country->setPrimaryCulture("culture1");

	V3::Country country;
	country.setTag("SWE");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_1", {people("culture1", "catholic", 25), people("culture2", "catholic", 40)}));
	country.addSubState(makeSubState("STATE_TEST_2", {people("culture2", "catholic", 5), people("vic3culture", "catholic", 20)}));
	country.addSubState(makeSubState("STATE_TEST_2", {people("vic3culture", "catholic", 10)}));
	convert(country, conversion);

	EXPECT_THAT(country.getProcessedData().cultures, testing::UnorderedElementsAre("culture1"));
}

TEST(V3World_CountryTests, VanillaTagsKeepVanillaColorsWhileOthersTakeEU5Colors)
{
	auto conversion = prepConversion();
	std::stringstream vanillaDefinition("color = { 1 2 3 } primary_unit_color = { 4 5 6 } country_type = recognized");
	V3::Country swe;
	swe.setTag("SWE");
	swe.initializeCountry(vanillaDefinition);
	swe.setSourceCountry(prepEU5Country("SWE", "color = rgb { 10 20 30 }"));
	convert(swe, conversion);

	V3::Country x01;
	x01.setTag("X01");
	x01.setSourceCountry(prepEU5Country("SVE", "color = rgb { 10 20 30 }"));
	convert(x01, conversion);

	EXPECT_EQ(commonItems::Color(std::array{1, 2, 3}), swe.getProcessedData().color); // Red Venice FTW.
	EXPECT_EQ(commonItems::Color(std::array{4, 5, 6}), swe.getProcessedData().primaryUnitColor);
	EXPECT_EQ(commonItems::Color(std::array{10, 20, 30}), x01.getProcessedData().color);
	EXPECT_FALSE(x01.getProcessedData().primaryUnitColor);
}

TEST(V3World_CountryTests, ColonialSubjectsFluctuateAwayFromTheirOverlordsColor)
{
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("C01", "color = rgb { 100 100 100 }");
	eu5Country->setOverlord("CAS", "colonial_nation");
	ASSERT_TRUE(eu5Country->isColony());

	V3::Country country;
	country.setTag("C01");
	country.setSourceCountry(eu5Country);
	convert(country, conversion);

	ASSERT_TRUE(country.getProcessedData().color);
	EXPECT_NE(commonItems::Color(std::array{100, 100, 100}), *country.getProcessedData().color);
}

TEST(V3World_CountryTests, EU5CountryWithNothingFallsBackOnItsPeople)
{
	// No color, no rank, no culture, no religion, no name. A modded save through three converters can look like this.
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("ZZZ", "color = garbage country_rank_history = 7");

	V3::Country country;
	country.setTag("X01");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_1", {people("culture2", "catholic", 3), people("culture1", "protestant", 7)}));

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convert(country, conversion);
	std::cout.rdbuf(stdOutBuf);

	const auto& data = country.getProcessedData();
	EXPECT_TRUE(data.color); // painted by us
	EXPECT_EQ("principality", data.tier);
	EXPECT_THAT(data.cultures, testing::UnorderedElementsAre("culture1")); // the dominant one
	EXPECT_EQ("protestant", data.religion);										  // the dominant one
	EXPECT_EQ("STATE_TEST_1", data.capitalStateName);
	EXPECT_EQ("X01", country.getName("english"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     EU5 ZZZ had no primary culture."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     X01 takes the culture of its people: culture1."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     X01 takes the religion of its people: protestant."));
	const auto& gaps = country.getConversionGaps();
	EXPECT_TRUE(gaps.colorless);
	EXPECT_TRUE(gaps.nameless);
	EXPECT_TRUE(gaps.religionFallback);
	EXPECT_FALSE(gaps.religionless);
	EXPECT_TRUE(gaps.cultureFallback);
	EXPECT_FALSE(gaps.cultureless);
}

TEST(V3World_CountryTests, EU5CountryIgnoresForcedDecentralizedVanillaData)
{
	// Decentralized World turned vanilla SWE into a decentralized placeholder somewhere far away. EU5 Sweden wants none of that.
	auto conversion = prepConversion();
	std::stringstream dwDefinition("country_type = decentralized tier = city_state cultures = { saami } religion = animist capital = STATE_TEST_4");
	std::stringstream vanillaDefinition("color = hsv360{ 20 80 80 } country_type = recognized");
	V3::Country country;
	country.setTag("SWE");
	country.initializeCountry(dwDefinition);
	country.storeVanillaCountryType(vanillaDefinition);
	ASSERT_TRUE(country.isVanillaForcedDecentralized());

	const auto eu5Country = prepEU5Country("SWE", "");
	country.setSourceCountry(eu5Country); // a landless EU5 Sweden without culture or religion

	convert(country, conversion);

	const auto& data = country.getProcessedData();
	EXPECT_TRUE(data.cultures.empty());					  // not saami
	EXPECT_TRUE(data.religion.empty());					  // not animist
	EXPECT_NE("decentralized", data.type);				  // not DW's
	EXPECT_EQ("principality", data.tier);				  // not DW's city_state
	EXPECT_EQ("STATE_TEST_4", data.capitalStateName); // a landless definition may borrow a capital, it takes nobody's land.
}

TEST(V3World_CountryTests, VanillaTypeSurvivesHsv360Colors)
{
	// ignoreItem used to stumble over hsv360{} and took every later country_type in the file with it. commonItems knows it now.
	std::stringstream input;
	input << "color = hsv360{ 20 80 80 }\n";
	input << "secondary_unit_color = hsv360 { 20 80 80 }\n";
	input << "country_type = unrecognized\n";
	V3::Country country;
	country.storeVanillaCountryType(input);

	ASSERT_TRUE(country.getVanillaData());
	EXPECT_EQ("unrecognized", country.getVanillaData()->vanillaType);
}

TEST(V3World_CountryTests, CapitalFallsBackOnLandWeHold)
{
	auto conversion = prepConversion();
	const auto eu5Country = prepEU5Country("SWE", "");
	V3::Country country;
	country.setTag("SWE");
	country.setSourceCountry(eu5Country);
	country.addSubState(makeSubState("STATE_TEST_3", {people("culture1", "catholic", 1)})); // no capital flag anywhere
	convert(country, conversion);

	EXPECT_EQ("STATE_TEST_3", country.getProcessedData().capitalStateName);
}

TEST(V3World_CountryTests, LandlessCountryLivesInItsPeoplesHomeland)
{
	// No land, no vanilla definition, no cores: an 1828 save's ACA69. Its people's homeland is the nearest thing to home.
	auto conversion = prepConversion();
	conversion.clayManager.getStates().at("STATE_TEST_2")->addHomeland("vic3culture");
	V3::Country country;
	country.setTag("X01");
	const auto eu5Country = prepEU5Country("ACA", "");
	eu5Country->setPrimaryCulture("culture3");
	country.setSourceCountry(eu5Country);
	convert(country, conversion);
	EXPECT_TRUE(country.getProcessedData().capitalStateName.empty()); // homelands aren't known yet
	country.findCapitalAmongHomelands(conversion.clayManager);

	EXPECT_THAT(country.getProcessedData().cultures, testing::ElementsAre("vic3culture"));
	EXPECT_EQ("STATE_TEST_2", country.getProcessedData().capitalStateName);
}

TEST(V3World_CountryTests, VanillaCapitalWeLostMovesToStateWeHold)
{
	std::stringstream input;
	input << "country_type = decentralized capital = STATE_TEST_1 is_named_from_capital = yes";
	V3::Country country;
	country.setTag("AAA");
	country.initializeCountry(input);
	country.addSubState(makeSubState("STATE_TEST_2", {}));

	country.copyVanillaData(V3::LocalizationLoader());

	EXPECT_EQ("STATE_TEST_2", country.getProcessedData().capitalStateName);
	EXPECT_FALSE(country.getProcessedData().is_named_from_capital);
}

TEST(V3World_CountryTests, ConvertingWithoutEU5CountryDoesNothing)
{
	auto conversion = prepConversion();
	V3::Country country;
	country.setTag("AAA");

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convert(country, conversion);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(country.getProcessedData().cultures.empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Converting AAA from EU5 without an EU5 country? Nothing to convert from."));
}

TEST(V3World_CountryTests, CensusSumsSubStateDemographics)
{
	V3::Country country;
	country.addSubState(makeSubState("STATE_TEST_1", {people("culture1", "catholic", 3), people("culture2", "catholic", 1)}));
	country.addSubState(makeSubState("STATE_TEST_2", {people("culture1", "protestant", 2), people("", "catholic", 9)})); // nameless don't count

	const auto census = country.getCensus();

	EXPECT_EQ(2, census.size());
	EXPECT_DOUBLE_EQ(5, census.at("culture1"));
	EXPECT_DOUBLE_EQ(1, census.at("culture2"));
}

namespace
{
std::shared_ptr<V3::SubState> makeAdminSubState(const std::shared_ptr<V3::Country>& country, const int population, const double workforceCap)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_ADMIN");
	const auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{});
	V3::SubStatePops pops;
	pops.addPop(V3::Pop("swedish", "catholic", "peasants", population));
	subState->setSubStatePops(pops);
	subState->setWorkforceCap(workforceCap);
	subState->setOwner(country);
	country->addSubState(subState);
	return subState;
}

V3::Building makeAdminBlueprint()
{
	V3::Building blueprint;
	blueprint.setName("building_government_administration");
	blueprint.setWorkersPerLevel(500);
	return blueprint;
}
} // namespace

TEST(V3World_CountryTests, govAdminsNeverGenerateMoreThanTheTarget)
{
	const auto country = std::make_shared<V3::Country>();
	const auto subState = makeAdminSubState(country, 1000000, 100000);

	// 95 bureaucracy wanted, 10 a level plus 1% throughput per level. 8 levels make 86.4, a 9th would make 97.2 - clerks nobody needs.
	country->distributeGovAdmins(95, 10, {}, makeAdminBlueprint());

	ASSERT_EQ(1, subState->getBuildings().size());
	EXPECT_EQ(8, subState->getBuildings()[0]->getLevel());
	EXPECT_DOUBLE_EQ(4000, subState->getEmployment());
}

TEST(V3World_CountryTests, govAdminsNeverEmployMoreThanTheWorkforceAllows)
{
	const auto country = std::make_shared<V3::Country>();
	const auto subState = makeAdminSubState(country, 1000000, 2600);

	country->distributeGovAdmins(95, 10, {}, makeAdminBlueprint());

	ASSERT_EQ(1, subState->getBuildings().size());
	EXPECT_EQ(5, subState->getBuildings()[0]->getLevel()); // 2600 people, 500 clerks a level.
	EXPECT_LE(subState->getEmployment(), subState->getWorkforceCap());
}

TEST(V3World_CountryTests, noTargetNoGovAdmins)
{
	const auto country = std::make_shared<V3::Country>();
	const auto subState = makeAdminSubState(country, 1000000, 100000);
	const auto empty = makeAdminSubState(country, 1000000, 0); // nobody to hire here.

	country->distributeGovAdmins(0, 10, {}, makeAdminBlueprint());
	country->distributeGovAdmins(-50, 10, {}, makeAdminBlueprint()); // garbage target.
	country->distributeGovAdmins(95, 0, {}, makeAdminBlueprint());	  // garbage PM.

	EXPECT_TRUE(subState->getBuildings().empty());
	EXPECT_TRUE(empty->getBuildings().empty());
}

TEST(V3World_CountryTests, administrationCoversWhatTheFreeBureaucracyDoesNotAndOnlyTheWesternizedInFull)
{
	// 15 generals at 10 each use 150 bureaucracy. The game gives 100 free.
	V3::ProcessedData data;
	for (auto i = 0; i < 15; ++i)
	{
		V3::Character general;
		general.general = true;
		data.characters.emplace_back(general);
	}
	V3::Country unwesternized;
	unwesternized.setProcessedData(data);
	data.westernized = true;
	V3::Country westernized;
	westernized.setProcessedData(data);
	data.characters.resize(5); // 50, under the free 100.
	V3::Country small;
	small.setProcessedData(data);

	const V3::Vic3DefinesLoader defines;
	EXPECT_DOUBLE_EQ(50, westernized.calculateBureaucracyTarget({}, defines));
	EXPECT_DOUBLE_EQ(37.5, unwesternized.calculateBureaucracyTarget({}, defines)); // three quarters
	EXPECT_DOUBLE_EQ(0, small.calculateBureaucracyTarget({}, defines));
}

TEST(V3World_CountryTests, citizenshipLawDecidesWhoIsDiscriminated)
{
	// swedish and danish share heritage and language, finnish only heritage, sami neither.
	mappers::CultureMapper cultureMapper;
	mappers::CultureDef swedish, danish, finnish, sami;
	swedish.name = "swedish";
	swedish.heritage = "heritage_scandinavian";
	swedish.language = "language_scandinavian";
	danish.name = "danish";
	danish.heritage = "heritage_scandinavian";
	danish.language = "language_scandinavian";
	finnish.name = "finnish";
	finnish.heritage = "heritage_scandinavian";
	finnish.language = "language_finnic";
	sami.name = "sami";
	sami.heritage = "heritage_sami";
	sami.language = "language_sami";
	cultureMapper.setV3CultureDefinitions({{"swedish", swedish}, {"danish", danish}, {"finnish", finnish}, {"sami", sami}});

	using LEVEL = V3::ProcessedData::DISCRIMINATION_LEVEL;
	const auto discriminated = [&cultureMapper](LEVEL level, const std::string& culture) {
		V3::Country country;
		V3::ProcessedData data;
		data.cultures = {"swedish"};
		data.discriminationLevel = level;
		country.setProcessedData(data);
		return country.isCultureDiscriminated(culture, cultureMapper);
	};

	for (const auto level:
		 {LEVEL::Ethnostate, LEVEL::National_Supremacy, LEVEL::Racial_Segregation, LEVEL::Cultural_Exclusion, LEVEL::Multicultural, LEVEL::Unknown})
		EXPECT_FALSE(discriminated(level, "swedish")); // never our own.

	EXPECT_TRUE(discriminated(LEVEL::Ethnostate, "danish"));
	EXPECT_FALSE(discriminated(LEVEL::National_Supremacy, "danish"));
	EXPECT_TRUE(discriminated(LEVEL::National_Supremacy, "finnish"));
	EXPECT_FALSE(discriminated(LEVEL::Racial_Segregation, "finnish"));
	EXPECT_TRUE(discriminated(LEVEL::Racial_Segregation, "sami"));
	EXPECT_TRUE(discriminated(LEVEL::Cultural_Exclusion, "sami"));
	EXPECT_FALSE(discriminated(LEVEL::Multicultural, "sami"));
	EXPECT_TRUE(discriminated(LEVEL::Unknown, "danish"));				  // no law, no mercy.
	EXPECT_TRUE(discriminated(LEVEL::Racial_Segregation, "aliens")); // cultures we've never heard of share nothing.
}

TEST(V3World_CountryTests, OneProvinceMakesACityState)
{
	auto conversion = prepConversion();
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_TEST_1");

	// A kingdom by EU5's word, but down to a single Vic3 province.
	V3::Country city;
	city.setTag("CIT");
	city.setSourceCountry(prepEU5Country("CIT", "country_rank_history = { { country_rank = rank_kingdom } }"));
	city.addSubState(std::make_shared<V3::SubState>(state, V3::ProvinceMap{{"x000001", std::make_shared<V3::Province>()}}));
	convert(city, conversion);
	EXPECT_EQ("city_state", city.getProcessedData().tier);

	// Two provinces are a kingdom again.
	V3::Country kingdom;
	kingdom.setTag("KIN");
	kingdom.setSourceCountry(prepEU5Country("KIN", "country_rank_history = { { country_rank = rank_kingdom } }"));
	kingdom.addSubState(
		 std::make_shared<V3::SubState>(state, V3::ProvinceMap{{"x000001", std::make_shared<V3::Province>()}, {"x000002", std::make_shared<V3::Province>()}}));
	convert(kingdom, conversion);
	EXPECT_EQ("kingdom", kingdom.getProcessedData().tier);
}

TEST(V3World_CountryTests, DownTieringTurnsEmpiresIntoKingdomsUnlessVic3HasThemAsEmpires)
{
	auto conversion = prepConversion();

	// The Holy Roman Empire, which Vic3 never heard of, is an empire in EU5. Downtiered, it maps as a kingdom.
	V3::Country hre;
	hre.setTag("HRE");
	hre.setSourceCountry(prepEU5Country("HRE", "country_rank_history = { { country_rank = rank_empire } }"));
	hre.addSubState(makeSubState("STATE_TEST_1", {people("vic3culture", "vic3protestant", 10)}, true));
	convertDownTiered(hre, conversion);
	EXPECT_EQ("kingdom", hre.getProcessedData().tier);

	// Not downtiered, it stays the empire EU5 says.
	V3::Country hre2;
	hre2.setTag("HRE");
	hre2.setSourceCountry(prepEU5Country("HRE", "country_rank_history = { { country_rank = rank_empire } }"));
	hre2.addSubState(makeSubState("STATE_TEST_1", {people("vic3culture", "vic3protestant", 10)}, true));
	std::stringstream empires("empire = { rank = rank_empire }");
	conversion.tierMapper.loadMappingRules(empires);
	convert(hre2, conversion);
	EXPECT_EQ("empire", hre2.getProcessedData().tier);

	// Decentralized World has a tribal China, but in Vic3 itself it's an empire. Downtiered, it still is one.
	V3::Country chi;
	chi.setTag("CHI");
	std::stringstream dwDefinition("country_type = decentralized tier = principality");
	std::stringstream vanillaDefinition("country_type = unrecognized tier = empire");
	chi.initializeCountry(dwDefinition);
	chi.storeVanillaCountryType(vanillaDefinition);
	chi.setSourceCountry(prepEU5Country("CHI", "country_rank_history = { { country_rank = rank_empire } }"));
	chi.addSubState(makeSubState("STATE_TEST_1", {people("vic3culture", "vic3protestant", 10)}, true));
	convertDownTiered(chi, conversion);
	EXPECT_EQ("empire", chi.getProcessedData().tier);

	// Sweden is a kingdom in EU5 but Vic3 has it as a grand principality. EU5's word counts.
	V3::Country swe;
	swe.setTag("SWE");
	std::stringstream vanillaSweden("tier = grand_principality");
	swe.initializeCountry(vanillaSweden);
	swe.setSourceCountry(prepEU5Country("SWE", "country_rank_history = { { country_rank = rank_kingdom } }"));
	swe.addSubState(makeSubState("STATE_TEST_1", {people("vic3culture", "vic3protestant", 10)}, true));
	convertDownTiered(swe, conversion);
	EXPECT_EQ("kingdom", swe.getProcessedData().tier);
}

TEST(V3World_CountryTests, AdjectiveFallsBackOnName)
{
	V3::Country country;
	country.setTag("M48");
	EXPECT_EQ("M48_ADJ", country.getAdjective("french")); // nothing to go on

	V3::ProcessedData data;
	data.namesByLanguage = {{"english", "Chunsa"}, {"french", "Chounsa"}};
	country.setProcessedData(data);
	EXPECT_EQ("Chounsa", country.getAdjective("french"));
	EXPECT_EQ("Chunsa", country.getAdjective("german")); // english name

	data.adjectivesByLanguage = {{"english", "Chunsan"}};
	country.setProcessedData(data);
	EXPECT_EQ("Chunsan", country.getAdjective("french")); // an adjective, even in english, beats a name
}

TEST(V3World_CountryTests, BrokenVanillaColorsAreReportedAndLeftUnset)
{
	std::stringstream input;
	input << "color = { 255 0 }\n";
	input << "primary_unit_color = nonexistent_color\n";
	input << "secondary_unit_color = { 1 }\n";
	input << "tertiary_unit_color = { 7 8 9 }\n";
	input << "tier = kingdom\n";

	const std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	V3::Country country;
	country.setTag("SWE");
	country.initializeCountry(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country SWE color is broken: Color has wrong number of components"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country SWE primary unit color is broken: nonexistent_color was not a cached color"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country SWE secondary unit color is broken: Color has wrong number of components"));
	EXPECT_FALSE(country.getVanillaData()->color);
	EXPECT_FALSE(country.getVanillaData()->primaryUnitColor);
	EXPECT_FALSE(country.getVanillaData()->secondaryUnitColor);
	EXPECT_EQ(commonItems::Color(std::array{7, 8, 9}), country.getVanillaData()->tertiaryUnitColor);
	EXPECT_EQ("kingdom", country.getVanillaData()->tier);
}
