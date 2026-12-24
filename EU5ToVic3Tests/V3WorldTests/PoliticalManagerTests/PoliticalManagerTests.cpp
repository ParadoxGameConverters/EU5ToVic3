#include "ClayManager/ClayManager.h"
#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceManager/EU5Location.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <ranges>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

std::map<std::string, std::shared_ptr<EU5::Country>> prepCountries()
{
	const auto ta2 = std::make_shared<EU5::Country>("TA2", 2);
	const auto ta3 = std::make_shared<EU5::Country>("TA3", 3);
	const auto ta9 = std::make_shared<EU5::Country>("TA9", 9);
	return {{"TA2", ta2}, {"TA3", ta3}, {"TA9", ta9}};
}

struct SourceData
{
	EU5::CultureLoader cultureLoader;
	EU5::ReligionLoader religionLoader;
	mappers::CultureMapper cultureMapper;
	mappers::ReligionMapper religionMapper;
};

SourceData prepSourceData(const V3::ClayManager& clayManager, const std::string& cultureRules = {}, const std::string& religionRules = {})
{
	// EU5 knows culture1-4 and catholic/protestant/anglican. Without rules everyone passes through as themselves.
	SourceData data;
	const commonItems::Color::Factory colorFactory;
	std::stringstream cultures("culture1 = {} culture2 = {} culture3 = {} culture4 = {}");
	data.cultureLoader.loadCultures(cultures, colorFactory);
	std::stringstream religions("catholic = {} protestant = {} anglican = {}");
	data.religionLoader.loadReligions(religions, colorFactory);

	std::stringstream cultureRuleStream(cultureRules);
	data.cultureMapper.loadMappingRules(cultureRuleStream);
	data.cultureMapper.expandCulturalMappings(clayManager, data.cultureLoader, data.religionLoader);
	std::stringstream religionRuleStream(religionRules);
	data.religionMapper.loadMappingRules(religionRuleStream);
	data.religionMapper.expandReligionMappings(data.religionLoader.getAllReligions());
	return data;
}

void convertDemographics(const V3::PopManager& popManager, const V3::ClayManager& clayManager)
{
	auto data = prepSourceData(clayManager);
	popManager.convertDemographics(clayManager, data.cultureMapper, data.religionMapper, data.cultureLoader, data.religionLoader);
}

void convertAllCountries(const V3::PoliticalManager& politicalManager, const V3::ClayManager& clayManager)
{
	auto data = prepSourceData(clayManager);
	politicalManager.convertAllCountries(clayManager,
		 data.cultureMapper,
		 data.religionMapper,
		 data.cultureLoader,
		 data.religionLoader,
		 V3::LocalizationLoader(),
		 EU5::EU5LocalizationLoader());
}

std::tuple<V3::PoliticalManager, V3::PopManager, V3::ClayManager> prepManagers()
{
	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(2, "loc02_land");
	provinceManager.registerLocation(3, "loc03_land");
	provinceManager.registerLocation(4, "loc04_wasteland");
	provinceManager.registerLocation(9, "loc09_land");
	std::stringstream locationStream;
	locationStream << "locations = { 2 = {} 3 = {} 4 = {} 9 = {} }\n";
	provinceManager.loadProvinces(locationStream);
	const auto& locations = provinceManager.getAllLocations();
	locations.at("loc02_land")->setOwnerTag("TA2");
	locations.at("loc02_land")->addPop(EU5::Pop("peasants", "culture1", "catholic", 10));
	locations.at("loc03_land")->setOwnerTag("TA3");
	locations.at("loc03_land")->addPop(EU5::Pop("peasants", "culture2", "protestant", 1));
	locations.at("loc09_land")->setOwnerTag("TA9");
	locations.at("loc09_land")->addPop(EU5::Pop("peasants", "culture3", "anglican", 1));

	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings("TestFiles/configurables/province_mappings_chunks.txt");

	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	clayManager.generateChunks(provinceMapper, provinceManager);
	clayManager.unDisputeChunkOwnership(prepCountries());
	clayManager.splitChunksIntoSubStates();

	auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");
	V3::PoliticalManager politicalManager;
	politicalManager.initializeVanillaCountries(modFS, modFS);
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(prepCountries());
	clayManager.assignSubStateOwnership(politicalManager.getCountries(), *countryMapper);

	V3::PopManager popManager;
	popManager.initializeVanillaPops(modFS, 1.0);
	popManager.initializeDWPops(modFS, 1.0);
	convertDemographics(popManager, clayManager);

	return std::tuple{politicalManager, popManager, clayManager};
}

std::tuple<V3::PoliticalManager, V3::ClayManager, std::shared_ptr<mappers::CountryMapper>> prepSecessionWorld(const std::string& countryMappings = {})
{
	// region_a is recognized, region_b and region_c not.
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	auto countryMapper = std::make_shared<mappers::CountryMapper>();
	std::stringstream mappings(countryMappings);
	countryMapper->loadMappingRules(mappings);
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	std::stringstream input("recognized = { region_a }");
	politicalManager.loadSecessionNationMapperRules(input);
	std::stringstream releasables("GER = {} CAS = {} BOH = {}");
	politicalManager.loadReleasables(releasables);
	return std::tuple{politicalManager, clayManager, countryMapper};
}

void settle(const V3::ClayManager& clayManager, const std::string& stateName, const std::vector<std::string>& homelands, const std::vector<V3::Pop>& pops)
{
	const auto& state = clayManager.getStates().at(stateName);
	auto subState = std::make_shared<V3::SubState>();
	V3::SubStatePops subStatePops;
	subStatePops.setPops(pops);
	subState->setSubStatePops(subStatePops);
	state->addSubState(subState);
	for (const auto& homeland: homelands)
		state->addHomeland(homeland);
}

void addNation(V3::PoliticalManager& politicalManager, const std::string& tag, const std::string& culture, const std::string& type)
{
	auto country = std::make_shared<V3::Country>();
	country->setTag(tag);
	V3::ProcessedData data;
	data.cultures = {culture};
	data.type = type;
	country->setProcessedData(data);
	politicalManager.addCountry({tag, country});
}

std::shared_ptr<EU5::Country> prepDeadCountry(const std::string& tag, const std::string& culture, const std::string& rank, const std::string& name)
{
	std::stringstream input("country_rank_history = { { country_rank = " + rank + " } } color = rgb { 220 20 60 }");
	auto country = std::make_shared<EU5::Country>(input, 1);
	country->setTag(tag);
	country->setPrimaryCulture(culture);
	if (!name.empty())
		country->setLocalizationName("english", name);
	return country;
}

std::string foundSecessionNations(V3::PoliticalManager& politicalManager,
	 const V3::ClayManager& clayManager,
	 const mappers::CultureMapper& cultureMapper = mappers::CultureMapper(),
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& deadCountries = {})
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.generateSecessionNations(clayManager, cultureMapper, V3::LocalizationLoader(), deadCountries);
	std::cout.rdbuf(stdOutBuf);
	return log.str();
}
} // namespace

TEST(V3World_PoliticalManagerTests, PoliticalManagerCanInitializeVanillaCountries)
{
	V3::PoliticalManager politicalManager;

	EXPECT_EQ(0, politicalManager.getCountries().size());

	politicalManager.initializeVanillaCountries(modFS, modFS);

	ASSERT_EQ(4, politicalManager.getCountries().size());

	const auto& country1 = politicalManager.getCountry("TAG");
	const auto& country2 = politicalManager.getCountry("GAT");
	const auto& country3 = politicalManager.getCountry("TGA");
	const auto& country4 = politicalManager.getCountry("CCC");

	EXPECT_EQ("TAG", country1->getTag());
	EXPECT_EQ("GAT", country2->getTag());
	EXPECT_EQ("TGA", country3->getTag());
	EXPECT_EQ("CCC", country4->getTag());

	EXPECT_FALSE(politicalManager.isTagDecentralized("TAG"));
	EXPECT_FALSE(politicalManager.isTagDecentralized("GAT"));
	EXPECT_FALSE(politicalManager.isTagDecentralized("TGA"));
	EXPECT_TRUE(politicalManager.isTagDecentralized("CCC"));
	EXPECT_FALSE(politicalManager.isTagDecentralized("NON"));
	EXPECT_FALSE(politicalManager.getCountry("NON"));
}

TEST(V3World_PoliticalManagerTests, PoliticalManagerCanImportCountries)
{
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");

	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(prepCountries());

	EXPECT_EQ(3, politicalManager.getCountries().size());

	const auto& country1 = politicalManager.getCountries().at("GA2");
	const auto& country2 = politicalManager.getCountries().at("X00");
	const auto& country3 = politicalManager.getCountries().at("GA9");

	EXPECT_EQ("TA2", country1->getSourceCountry()->getTag());
	EXPECT_EQ("TA3", country2->getSourceCountry()->getTag());
	EXPECT_EQ("TA9", country3->getSourceCountry()->getTag());
}

TEST(V3World_PoliticalManagerTests, UninitializedEU5CountriesAreNotImported)
{
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");
	std::map<std::string, std::shared_ptr<EU5::Country>> countries = {{"TA2", nullptr}, {"TA9", std::make_shared<EU5::Country>("TA9", 9)}};

	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.importEU5Countries(countries);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] EU5 country TA2 is not initialized. Not importing.)"));
	EXPECT_EQ(1, politicalManager.getCountries().size());
	EXPECT_TRUE(politicalManager.getCountries().contains("GA9"));
}

TEST(V3World_PoliticalManagerTests, PoliticalManagerCanConvertVanillaCountries)
{
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");

	V3::PoliticalManager politicalManager;

	EXPECT_EQ(0, politicalManager.getCountries().size());
	politicalManager.initializeVanillaCountries(modFS, modFS);
	EXPECT_EQ(4, politicalManager.getCountries().size()); // we have 4 vanilla vic3 countries, unrelated to eu5.
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(prepCountries());
	EXPECT_EQ(7, politicalManager.getCountries().size()); // we append the 3 imported eu5 countries.

	const auto& country1 = politicalManager.getCountries().at("GA2");
	const auto& country2 = politicalManager.getCountries().at("X00");
	const auto& country3 = politicalManager.getCountries().at("GA9");
	const auto& country4 = politicalManager.getCountries().at("TAG");
	const auto& country5 = politicalManager.getCountries().at("GAT");
	const auto& country6 = politicalManager.getCountries().at("TGA");
	const auto& country7 = politicalManager.getCountries().at("CCC");

	EXPECT_FALSE(country1->getProcessedData().color); // these 3 eu5 countries have no color.
	EXPECT_FALSE(country2->getProcessedData().color);
	EXPECT_FALSE(country3->getProcessedData().color);
	EXPECT_FALSE(country4->getProcessedData().color); // these 4 vanilla ones are also blank.
	EXPECT_FALSE(country5->getProcessedData().color);
	EXPECT_FALSE(country6->getProcessedData().color);
	EXPECT_FALSE(country7->getProcessedData().color);

	convertAllCountries(politicalManager, V3::ClayManager()); // now we process all of them.

	EXPECT_TRUE(country1->getProcessedData().color); // these 3 eu5 countries had no color in EU5, so they got painted.
	EXPECT_TRUE(country2->getProcessedData().color);
	EXPECT_TRUE(country3->getProcessedData().color);
	EXPECT_EQ(commonItems::Color(std::array{147, 130, 110}), country4->getProcessedData().color); // however these 4 vanilla ones have their color copied over.
	EXPECT_EQ(commonItems::Color(std::array{0.99f, 0.7f, 0.9f}), country5->getProcessedData().color); // since they are processed standalone.
	EXPECT_EQ(commonItems::Color(std::array{62, 122, 189}), country6->getProcessedData().color);
	EXPECT_EQ(commonItems::Color(std::array{62, 122, 190}), country7->getProcessedData().color);
}

TEST(V3World_PoliticalManagerTests, PoliticalManagerCanGenerateDecentralizedCountries)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();

	// link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land
	// We need to manually create an empty substate for this province so that it can spawn a country.
	auto state = clayManager.getStates().at("STATE_TEST_LAND3");
	auto prov5 = state->getProvinces().at("x000005");
	auto sub5 = std::make_shared<V3::SubState>(state, V3::ProvinceMap({std::pair("x000005", prov5)}));
	state->addSubState(sub5);

	politicalManager.generateDecentralizedCountries(clayManager, popManager);

	// this link will produce a decentralized state with a single substate containing loc04->x5 province.
	// name will be X01 as X00 is already taken by TA3 finding no mapping in country_mappings.txt.

	ASSERT_TRUE(politicalManager.getCountries().contains("X01"));
	const auto& x01 = politicalManager.getCountries().at("X01");
	EXPECT_FALSE(x01->getSourceCountry()); // this country has no EU5 source.

	ASSERT_EQ(1, x01->getSubStates().size());
	const auto& substate = x01->getSubStates()[0];
	EXPECT_TRUE(substate->getProvinces().contains("x000005"));
	ASSERT_TRUE(substate->getOwnerTag());
	EXPECT_EQ("X01", *substate->getOwnerTag());

	// culture is based on original population of STATE_TEST_LAND3 in vanilla installation, thus, swedish.
	EXPECT_TRUE(x01->getProcessedData().cultures.contains("swedish"));
}

TEST(V3World_PoliticalManagerTests, DecentralizedCountriesCanBeFilled)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();

	// link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land
	// We need to manually create an empty substate for this province so that it can spawn a country.
	auto state = clayManager.getStates().at("STATE_TEST_LAND3");
	auto prov5 = state->getProvinces().at("x000005");
	auto sub5 = std::make_shared<V3::SubState>(state, V3::ProvinceMap({std::pair("x000005", prov5)}));
	state->addSubState(sub5);

	politicalManager.generateDecentralizedCountries(clayManager, popManager);
	convertAllCountries(politicalManager, clayManager);

	ASSERT_TRUE(politicalManager.getCountries().contains("X01"));
	const auto& x01 = politicalManager.getCountries().at("X01");

	// Name is "generated". Don't need locmappers for simple capitalization example.
	EXPECT_EQ("Swedish Federation", x01->getName("english"));
}

TEST(V3World_PoliticalManagerTests, WorldPopCountSumsCountries)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();
	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	// GA2 holds LAND1 and LAND2 with 11 thousand EU5 people, GA9 holds LAND4 with a thousand.
	EXPECT_EQ(11000, politicalManager.getCountry("GA2")->getPopCount());
	EXPECT_EQ(1000, politicalManager.getCountry("GA9")->getPopCount());
	EXPECT_EQ(12000, politicalManager.getWorldPopCount());
}

namespace
{
std::shared_ptr<V3::Country> prepTechCountry(const std::string& tag,
	 const double techs,
	 const int age,
	 const std::string& institutions,
	 const double literacy,
	 const double development,
	 const double population = 0,
	 const std::string& government = "")
{
	std::stringstream input("institutions={ " + institutions + " } last_months_population=" + std::to_string(population) +
									(government.empty() ? "" : " government={ type=" + government + " }"));
	const auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	eu5Country->setTag(tag);
	eu5Country->setTechs(techs, techs, techs);
	eu5Country->setAge(age);
	const auto location = std::make_shared<EU5::Location>(1, "loc_" + tag);
	std::stringstream locationInput("development = " + std::to_string(development));
	location->parseData(locationInput);
	std::stringstream popInput("size = 10 literacy = " + std::to_string(literacy));
	location->addPop(EU5::Pop(popInput));
	eu5Country->addLocation(location);

	const auto country = std::make_shared<V3::Country>();
	country->setTag(tag);
	country->setSourceCountry(eu5Country);
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_" + tag);
	country->addSubState(std::make_shared<V3::SubState>(state, V3::ProvinceMap{}));
	return country;
}

V3::PoliticalManager prepTechWorld()
{
	// A is the world leader, deep in the age of revolutions. D is nearly as good but stuck in the age of traditions. B has 60% of what A
	// has. C knows nothing at all.
	V3::PoliticalManager politicalManager;
	politicalManager.loadTechSetupMapperRules("TestFiles/configurables/tech_setup.txt");
	politicalManager.loadPopulationSetupMapperRules("TestFiles/configurables/population_setup.txt");
	politicalManager.addCountry({"AAA", prepTechCountry("AAA", 30, 6, "feudalism=yes legalism=yes meritocracy=yes", 55, 20)});
	politicalManager.addCountry({"DDD", prepTechCountry("DDD", 29, 1, "feudalism=yes legalism=yes meritocracy=yes", 12, 5)});
	politicalManager.addCountry({"BBB", prepTechCountry("BBB", 18, 6, "feudalism=yes legalism=yes meritocracy=yes", 12, 5)});
	politicalManager.addCountry({"CCC", prepTechCountry("CCC", 0, 0, "", 0, 0)});
	return politicalManager;
}
} // namespace

TEST(V3World_PoliticalManagerTests, WesternizationFollowsEU5AdvancesAndInstitutions)
{
	auto politicalManager = prepTechWorld();
	const mappers::CultureMapper cultureMapper;
	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

	// Deficit is measured against the leading pack. Nobody has people here, so that is the leader, AAA. Up to 20% behind is 100, 50% is 0.
	const auto& aaa = politicalManager.getCountry("AAA")->getProcessedData();
	EXPECT_TRUE(aaa.westernized);
	EXPECT_EQ("recognized", aaa.type);
	EXPECT_DOUBLE_EQ(100, aaa.civLevel);
	// BBB is 40% behind: a third of the way from 50% to 20%.
	const auto& bbb = politicalManager.getCountry("BBB")->getProcessedData();
	EXPECT_FALSE(bbb.westernized);
	EXPECT_EQ("unrecognized", bbb.type);
	EXPECT_NEAR(100.0 / 3, bbb.civLevel, 0.0001);
	// DDD is a third of a tech behind: still way over 100.
	EXPECT_EQ("recognized", politicalManager.getCountry("DDD")->getProcessedData().type);
	// CCC has nothing, and is missing 3 institutions on top of it.
	EXPECT_EQ("decentralized", politicalManager.getCountry("CCC")->getProcessedData().type);
	EXPECT_THAT(politicalManager.getCountry("CCC")->getProcessedData().laws, testing::UnorderedElementsAre("law_debt_slavery"));
}

TEST(V3World_PoliticalManagerTests, LateGameTechDeficitIsMeasuredAgainstTheLeader)
{
	// By 1782 a lone bishopric has 600 advance points and the rest of Europe some 450. The bar is the leading pack: going down from the
	// top until a tenth of the world's people is counted, that's 450. France at 400 is 11% behind and westernized. Mali at 200 is nothing.
	// Against the bishopric, France would be a third behind, and counting the deficit in techs, everyone would end up decentralized.
	V3::PoliticalManager politicalManager;
	politicalManager.loadTechSetupMapperRules("TestFiles/configurables/tech_setup.txt");
	politicalManager.loadPopulationSetupMapperRules("TestFiles/configurables/population_setup.txt");
	politicalManager.addCountry({"ERF", prepTechCountry("ERF", 600, 4, "feudalism=yes legalism=yes", 30, 10, 5)});
	politicalManager.addCountry({"FRA", prepTechCountry("FRA", 400, 4, "feudalism=yes legalism=yes", 30, 10, 2000)});
	politicalManager.addCountry({"MAL", prepTechCountry("MAL", 200, 4, "feudalism=yes legalism=yes", 10, 5, 500)});
	for (const auto& tag: {"EU1", "EU2", "EU3", "EU4", "EU5", "EU6", "EU7"})
		politicalManager.addCountry({tag, prepTechCountry(tag, 450, 4, "feudalism=yes legalism=yes", 30, 10, 300)});
	const mappers::CultureMapper cultureMapper;

	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

	EXPECT_EQ("recognized", politicalManager.getCountry("ERF")->getProcessedData().type);
	EXPECT_EQ("recognized", politicalManager.getCountry("FRA")->getProcessedData().type);
	EXPECT_EQ("decentralized", politicalManager.getCountry("MAL")->getProcessedData().type);
}

TEST(V3World_PoliticalManagerTests, OnlyTribesGoDecentralized)
{
	// Everyone but the leader knows nothing. A tribe that knows nothing is a chiefdom, but a monarchy, republic, theocracy or horde that
	// knows nothing is still a state, and stays one, unrecognized.
	V3::PoliticalManager politicalManager;
	politicalManager.loadTechSetupMapperRules("TestFiles/configurables/tech_setup.txt");
	politicalManager.loadPopulationSetupMapperRules("TestFiles/configurables/population_setup.txt");
	politicalManager.addCountry({"AAA", prepTechCountry("AAA", 30, 6, "feudalism=yes", 55, 20, 1000, "monarchy")});
	politicalManager.addCountry({"TRI", prepTechCountry("TRI", 0, 0, "", 0, 0, 10, "tribe")});
	politicalManager.addCountry({"MON", prepTechCountry("MON", 0, 0, "", 0, 0, 10, "monarchy")});
	politicalManager.addCountry({"REP", prepTechCountry("REP", 0, 0, "", 0, 0, 10, "republic")});
	politicalManager.addCountry({"THE", prepTechCountry("THE", 0, 0, "", 0, 0, 10, "theocracy")});
	politicalManager.addCountry({"HRD", prepTechCountry("HRD", 0, 0, "", 0, 0, 10, "steppe_horde")});
	const auto landlessTribe = prepTechCountry("LTR", 0, 0, "", 0, 0, 10, "tribe");
	landlessTribe->setSubStates({});
	politicalManager.addCountry({"LTR", landlessTribe}); // may be released later, and that makes it a country.
	const mappers::CultureMapper cultureMapper;

	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

	EXPECT_EQ("decentralized", politicalManager.getCountry("TRI")->getProcessedData().type);
	EXPECT_EQ("unrecognized", politicalManager.getCountry("MON")->getProcessedData().type);
	EXPECT_EQ("unrecognized", politicalManager.getCountry("REP")->getProcessedData().type);
	EXPECT_EQ("unrecognized", politicalManager.getCountry("THE")->getProcessedData().type);
	EXPECT_EQ("unrecognized", politicalManager.getCountry("HRD")->getProcessedData().type);
	EXPECT_EQ("unrecognized", politicalManager.getCountry("LTR")->getProcessedData().type);
	// Only the chiefdom gets the decentralized setup.
	EXPECT_THAT(politicalManager.getCountry("TRI")->getProcessedData().laws, testing::UnorderedElementsAre("law_debt_slavery"));
	EXPECT_TRUE(politicalManager.getCountry("MON")->getProcessedData().laws.empty());
}

TEST(V3World_PoliticalManagerTests, ColoniesAndDominionsAreColonial)
{
	// Vic3 only takes colonial countries for dominions, so EU5 dominions go colonial along with the colonies.
	V3::PoliticalManager politicalManager;
	politicalManager.loadTechSetupMapperRules("TestFiles/configurables/tech_setup.txt");
	politicalManager.loadPopulationSetupMapperRules("TestFiles/configurables/population_setup.txt");
	politicalManager.addCountry({"GBR", prepTechCountry("GBR", 450, 4, "feudalism=yes legalism=yes", 30, 10, 2000)});
	politicalManager.addCountry({"MAS", prepTechCountry("MAS", 450, 4, "feudalism=yes legalism=yes", 30, 10, 300)});
	politicalManager.addCountry({"CAN", prepTechCountry("CAN", 450, 4, "feudalism=yes legalism=yes", 30, 10, 300)});
	politicalManager.getCountry("MAS")->getSourceCountry()->setOverlord("GBR", "colonial_nation");
	politicalManager.getCountry("CAN")->getSourceCountry()->setOverlord("GBR", "dominion");
	const mappers::CultureMapper cultureMapper;

	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

	EXPECT_EQ("recognized", politicalManager.getCountry("GBR")->getProcessedData().type);
	EXPECT_EQ("colonial", politicalManager.getCountry("MAS")->getProcessedData().type);
	EXPECT_EQ("colonial", politicalManager.getCountry("CAN")->getProcessedData().type);
}

TEST(V3World_PoliticalManagerTests, LiteracyAndWealthComeFromEU5PopsAndDevelopment)
{
	auto politicalManager = prepTechWorld();
	const mappers::CultureMapper cultureMapper;
	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

	const auto& aaa = politicalManager.getCountry("AAA")->getProcessedData();
	EXPECT_DOUBLE_EQ(0.55, aaa.literacy);
	EXPECT_THAT(aaa.populationEffects, testing::UnorderedElementsAre("effect_literacy_high", "effect_wealth_high"));
	const auto& ddd = politicalManager.getCountry("DDD")->getProcessedData();
	EXPECT_THAT(ddd.populationEffects, testing::UnorderedElementsAre("effect_literacy_low", "effect_wealth_low"));
}

TEST(V3World_PoliticalManagerTests, WealthComparesDevelopmentToTheWorlds)
{
	// The same 20 development is twice the average in a poor world, and nothing much in a rich one.
	const mappers::CultureMapper cultureMapper;
	for (const auto& [othersDevelopment, expectedEffect]: {std::pair{0.0, "effect_wealth_high"}, std::pair{60.0, "effect_wealth_low"}})
	{
		V3::PoliticalManager politicalManager;
		politicalManager.loadPopulationSetupMapperRules("TestFiles/configurables/population_setup.txt");
		politicalManager.addCountry({"AAA", prepTechCountry("AAA", 30, 6, "feudalism=yes", 55, 20)});
		politicalManager.addCountry({"BBB", prepTechCountry("BBB", 30, 6, "feudalism=yes", 55, othersDevelopment)});

		politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);

		EXPECT_TRUE(politicalManager.getCountry("AAA")->getProcessedData().populationEffects.contains(expectedEffect));
	}
}

TEST(V3World_PoliticalManagerTests, TechIsHandedOutByRankScaledByTheAgeWeAreIn)
{
	auto politicalManager = prepTechWorld();
	const mappers::CultureMapper cultureMapper;
	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::VanillaImport);
	politicalManager.setupTech();

	// Ranks: CCC 25%, BBB 50%, DDD 75%, AAA 100%. The age scales that: DDD in age 1 of 6 is at 12.5%, CCC in age 0 at nothing.
	EXPECT_THAT(politicalManager.getCountry("AAA")->getProcessedData().techs,
		 testing::UnorderedElementsAre("tech_p0", "tech_p20", "tech_p90", "tech_m0", "tech_m90", "tech_s0", "tech_s90"));
	EXPECT_THAT(politicalManager.getCountry("BBB")->getProcessedData().techs, testing::UnorderedElementsAre("tech_p0", "tech_p20", "tech_m0", "tech_s0"));
	EXPECT_THAT(politicalManager.getCountry("DDD")->getProcessedData().techs, testing::UnorderedElementsAre("tech_p0", "tech_m0", "tech_s0"));
	EXPECT_THAT(politicalManager.getCountry("CCC")->getProcessedData().techs, testing::UnorderedElementsAre("tech_p0", "tech_m0", "tech_s0"));
}

TEST(V3World_PoliticalManagerTests, EurocentrismOverridesTechWithCulture)
{
	// With eurocentrism on, culture decides: a westernization 10 culture is civilized no matter what.
	auto politicalManager = prepTechWorld();
	mappers::CultureMapper cultureMapper;
	std::stringstream rules("link = { westernization = 10 literacy = 10 industry = 10 traits = { heritage_good } }");
	cultureMapper.loadWesternizationRules(rules);
	mappers::CultureDef goodCulture;
	goodCulture.name = "goodculture";
	goodCulture.heritage = "heritage_good";
	cultureMapper.setV3CultureDefinitions({{"goodculture", goodCulture}});
	auto data = politicalManager.getCountry("CCC")->getProcessedData();
	data.cultures = {"goodculture"};
	politicalManager.getCountry("CCC")->setProcessedData(data);

	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::EuroCentric);

	EXPECT_EQ("recognized", politicalManager.getCountry("CCC")->getProcessedData().type);
	EXPECT_DOUBLE_EQ(2.0, politicalManager.getCountry("CCC")->getProcessedData().industryFactor);
}

TEST(V3World_PoliticalManagerTests, EurocentrismCapsCivLevelButNeverRaisesIt)
{
	// AAA leads the world and CCC knows nothing. Their culture's westernization is 6.
	auto politicalManager = prepTechWorld();
	mappers::CultureMapper cultureMapper;
	std::stringstream rules("link = { westernization = 6 traits = { heritage_scored } }");
	cultureMapper.loadWesternizationRules(rules);
	mappers::CultureDef culture;
	culture.name = "scored";
	culture.heritage = "heritage_scored";
	cultureMapper.setV3CultureDefinitions({{"scored", culture}});
	for (const auto& tag: {"AAA", "CCC"})
	{
		auto data = politicalManager.getCountry(tag)->getProcessedData();
		data.cultures = {"scored"};
		politicalManager.getCountry(tag)->setProcessedData(data);
	}

	politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::EuroCentric);

	EXPECT_DOUBLE_EQ(60.0, politicalManager.getCountry("AAA")->getProcessedData().civLevel);
	EXPECT_FALSE(politicalManager.getCountry("AAA")->getProcessedData().westernized);
	EXPECT_DOUBLE_EQ(0.0, politicalManager.getCountry("CCC")->getProcessedData().civLevel);
}

TEST(V3World_PoliticalManagerTests, EurocentrismScalesLiteracyByCulture)
{
	// AAA is 55% literate in EU5. Points below 5 take 20% of that each, points above add 10%.
	for (const auto& [score, literacy]: std::map<int, double>{{0, 0.0}, {3, 0.33}, {5, 0.55}, {10, 0.825}})
	{
		auto politicalManager = prepTechWorld();
		mappers::CultureMapper cultureMapper;
		std::stringstream rules("link = { westernization = 5 literacy = " + std::to_string(score) + " traits = { heritage_scored } }");
		cultureMapper.loadWesternizationRules(rules);
		mappers::CultureDef culture;
		culture.name = "scored";
		culture.heritage = "heritage_scored";
		cultureMapper.setV3CultureDefinitions({{"scored", culture}});
		auto data = politicalManager.getCountry("AAA")->getProcessedData();
		data.cultures = {"scored"};
		politicalManager.getCountry("AAA")->setProcessedData(data);

		politicalManager.determineAndApplyWesternization(cultureMapper, Configuration::EUROCENTRISM::EuroCentric);

		EXPECT_NEAR(literacy, politicalManager.getCountry("AAA")->getProcessedData().literacy, 0.0001);
	}
}

namespace
{
std::shared_ptr<V3::Country> prepLawCountry(const std::string& tag,
	 const std::string& culture,
	 const std::string& religion,
	 const bool coastal,
	 const std::string& government = "monarchy")
{
	std::stringstream input("government={ type=" + government + " }");
	const auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	eu5Country->setTag(tag);

	const auto country = std::make_shared<V3::Country>();
	country->setTag(tag);
	country->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.cultures = {culture};
	data.religion = religion;
	country->setProcessedData(data);

	const auto province = std::make_shared<V3::Province>();
	if (coastal)
		province->setCoastal();
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_" + tag);
	country->addSubState(std::make_shared<V3::SubState>(state, V3::ProvinceMap{{"x" + tag, province}}));
	return country;
}
} // namespace

TEST(V3World_PoliticalManagerTests, LawGroupsGoOnlyToThoseTheyAreFor)
{
	Mods mods;
	mods.emplace_back("Laws", "TestFiles/configurables/laws_mod/");
	const auto lawFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", mods);

	V3::PoliticalManager politicalManager;
	politicalManager.loadLawMapperRules("TestFiles/configurables/law_map.txt");
	politicalManager.loadLawDefinitions(lawFS);
	politicalManager.addCountry({"IND", prepLawCountry("IND", "bengali", "hindu", true)});
	politicalManager.addCountry({"BIH", prepLawCountry("BIH", "bengali", "sunni", false)});
	politicalManager.addCountry({"JAP", prepLawCountry("JAP", "japanese", "shinto", true)});

	mappers::CultureMapper cultureMapper;
	mappers::CultureDef bengali;
	bengali.name = "bengali";
	bengali.heritage = "heritage_bengali";
	mappers::CultureDef japanese;
	japanese.name = "japanese";
	japanese.heritage = "heritage_japanese";
	cultureMapper.setV3CultureDefinitions({{"bengali", bengali}, {"japanese", japanese}});
	cultureMapper.loadTraitDefinitions(lawFS); // heritage_bengali is South Asian, heritage_japanese East Asian.

	const V3::ClayManager clayManager;
	politicalManager.setupLaws(cultureMapper, clayManager);

	// Hindu South Asians get castes, Japanese get the edo system, muslim Bengalis neither. The landlocked get no navy.
	const auto& ind = politicalManager.getCountry("IND")->getProcessedData();
	EXPECT_EQ("british_indian_caste_system", ind.socialHierarchy);
	EXPECT_THAT(ind.laws, testing::UnorderedElementsAre("law_monarchy", "law_merchant_navy", "law_hindu_caste_codified", "law_religious_schools"));
	EXPECT_EQ(1, ind.institutions.at("institution_schools")); // illiterate, so no more, it costs money.
	const auto& bih = politicalManager.getCountry("BIH")->getProcessedData();
	EXPECT_TRUE(bih.socialHierarchy.empty());
	EXPECT_THAT(bih.laws, testing::UnorderedElementsAre("law_monarchy", "law_religious_schools"));
	const auto& jap = politicalManager.getCountry("JAP")->getProcessedData();
	EXPECT_EQ("edo_system", jap.socialHierarchy);
	EXPECT_THAT(jap.laws, testing::UnorderedElementsAre("law_monarchy", "law_merchant_navy", "law_intermediate_edo_system", "law_religious_schools"));
}

TEST(V3World_PoliticalManagerTests, LiterateCountriesGetSchoolsAtFullInvestment)
{
	Mods mods;
	mods.emplace_back("Laws", "TestFiles/configurables/laws_mod/");
	const auto lawFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", mods);

	V3::PoliticalManager politicalManager;
	politicalManager.loadLawMapperRules("TestFiles/configurables/law_map.txt");
	politicalManager.loadLawDefinitions(lawFS);

	// Republics map to no schools at all. Vic3 makes literate pops only from schools, so a literate republic gets the church's anyway.
	const auto lit = prepLawCountry("LIT", "dutch", "protestant", false, "republic");
	const auto ill = prepLawCountry("ILL", "dutch", "protestant", false, "republic");
	auto data = lit->getProcessedData();
	data.literacy = 0.4;
	lit->setProcessedData(data);
	data = ill->getProcessedData();
	data.literacy = 0.05;
	ill->setProcessedData(data);
	// A literate monarchy has its schools by its own laws. They're paid for in full too.
	const auto mon = prepLawCountry("MON", "dutch", "protestant", false);
	data = mon->getProcessedData();
	data.literacy = 0.2;
	mon->setProcessedData(data);
	politicalManager.addCountry({"LIT", lit});
	politicalManager.addCountry({"ILL", ill});
	politicalManager.addCountry({"MON", mon});

	const mappers::CultureMapper cultureMapper;
	const V3::ClayManager clayManager;
	politicalManager.setupLaws(cultureMapper, clayManager);

	EXPECT_TRUE(lit->getProcessedData().laws.contains("law_religious_schools"));
	EXPECT_EQ(3, lit->getProcessedData().institutions.at("institution_schools"));
	EXPECT_TRUE(ill->getProcessedData().laws.contains("law_no_schools"));
	EXPECT_FALSE(ill->getProcessedData().institutions.contains("institution_schools"));
	EXPECT_EQ(3, mon->getProcessedData().institutions.at("institution_schools"));
}

TEST(V3World_PoliticalManagerTests, ReleasablesTakeWholeStatesWhereTheyHoldMostOfThem)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();

	// DED died. Its core in STATE_TEST_LAND1 is that state's only province, which is well over 60% of it.
	auto ded = std::make_shared<V3::Country>();
	ded->setTag("DED");
	for (const auto& subState: clayManager.getSubStates())
		if (subState->getHomeStateName() == "STATE_TEST_LAND1")
			ded->addUnownedCoreSubState(subState);
	politicalManager.addCountry({"DED", ded});

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.expandReleasablesFootprint(clayManager);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(ded->getUnownedProvinces(), testing::UnorderedElementsAre("x000003"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[INFO] <> Expanded 1 releasables."));

	// The living keep their cores to themselves.
	for (const auto& [tag, country]: politicalManager.getCountries())
	{
		if (tag != "DED")
		{
			EXPECT_TRUE(country->getUnownedProvinces().empty()) << tag;
		}
	}
}

TEST(V3World_PoliticalManagerTests, ReleasablesTakeTheFaithOfTheirPeople)
{
	V3::PoliticalManager politicalManager;

	// SWE is dead. Its swedes at home are mostly protestant now. The many orthodox finns there aren't SWE's people.
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	V3::ProcessedData data;
	data.cultures = {"swedish"};
	data.religion = "catholic";
	swe->setProcessedData(data);
	auto core = std::make_shared<V3::SubState>();
	V3::SubStatePops pops;
	pops.setPops(
		 {V3::Pop("swedish", "protestant", "peasants", 100), V3::Pop("swedish", "catholic", "peasants", 20), V3::Pop("finnish", "orthodox", "peasants", 500)});
	core->setSubStatePops(pops);
	swe->addUnownedCoreSubState(core);
	politicalManager.addCountry({"SWE", swe});

	// NOR lives. It keeps its faith whatever its cores think.
	auto nor = std::make_shared<V3::Country>();
	nor->setTag("NOR");
	data.cultures = {"norwegian"};
	nor->setProcessedData(data);
	nor->addSubState(std::make_shared<V3::SubState>());
	auto norCore = std::make_shared<V3::SubState>();
	V3::SubStatePops norPops;
	norPops.setPops({V3::Pop("norwegian", "protestant", "peasants", 100)});
	norCore->setSubStatePops(norPops);
	nor->addUnownedCoreSubState(norCore);
	politicalManager.addCountry({"NOR", nor});

	politicalManager.alterReleasablesReligion();

	EXPECT_EQ("protestant", swe->getProcessedData().religion);
	EXPECT_EQ("catholic", nor->getProcessedData().religion);
}

TEST(V3World_PoliticalManagerTests, CulturesWithAHomelandAndNoNationGetALandlessOne)
{
	auto [politicalManager, clayManager, countryMapper] = prepSecessionWorld();
	settle(clayManager,
		 "STATE_TEST_LAND1",
		 {"polish", "german"},
		 {V3::Pop("polish", "catholic", "peasants", 70), V3::Pop("polish", "protestant", "peasants", 10), V3::Pop("german", "catholic", "peasants", 30)});
	settle(clayManager,
		 "STATE_TEST_LAND2",
		 {"german", "polish"},
		 {V3::Pop("german", "catholic", "peasants", 100), V3::Pop("polish", "catholic", "peasants", 20)});
	settle(clayManager, "STATE_TEST_LAND3", {"castilian"}, {V3::Pop("aragonese", "catholic", "peasants", 40), V3::Pop("castilian", "catholic", "peasants", 60)});
	settle(clayManager, "STATE_TEST_3", {"tatar"}, {V3::Pop("tatar", "sunni", "peasants", 100)});
	settle(clayManager, "STATE_TEST_4", {"ghost"}, {V3::Pop("tatar", "sunni", "peasants", 100)});
	addNation(politicalManager, "GER", "german", "recognized");
	addNation(politicalManager, "CAS", "castilian", "recognized");
	addNation(politicalManager, "TAT", "tatar", "decentralized"); // no nation to Vic3.

	const auto log = foundSecessionNations(politicalManager, clayManager);

	// Germans and castilians have nations, aragonese have no homeland, and no ghost lives in its homeland any more.
	ASSERT_EQ(5, politicalManager.getCountries().size());
	const auto& polish = politicalManager.getCountries().at("X00");
	EXPECT_THAT(polish->getProcessedData().cultures, testing::ElementsAre("polish"));
	EXPECT_EQ("recognized", polish->getProcessedData().type);						 // region_a.
	EXPECT_EQ("STATE_TEST_LAND1", polish->getProcessedData().capitalStateName); // most of the polish.
	EXPECT_EQ("catholic", polish->getProcessedData().religion);
	EXPECT_EQ("principality", polish->getProcessedData().tier);
	EXPECT_EQ("STATE_TEST_LAND1", polish->getName("english")); // after the capital, which has no localization here.
	EXPECT_EQ("polish", polish->getAdjective("english"));
	EXPECT_THAT(polish->getUnownedProvinces(), testing::UnorderedElementsAre("x000003", "x000004")); // every homeland state.
	EXPECT_TRUE(polish->getSubStates().empty());

	const auto& tatar = politicalManager.getCountries().at("X01");
	EXPECT_THAT(tatar->getProcessedData().cultures, testing::ElementsAre("tatar"));
	EXPECT_EQ("unrecognized", tatar->getProcessedData().type); // region_b. Never decentralized.
	EXPECT_EQ("STATE_TEST_3", tatar->getProcessedData().capitalStateName);
	EXPECT_THAT(tatar->getUnownedProvinces(), testing::UnorderedElementsAre("x123456", "x7890AB", "xCDEF12")); // not STATE_TEST_4.

	EXPECT_THAT(log, testing::HasSubstr("[INFO] <> Founded 2 nations, 0 of them after a dead EU5 country."));
}

TEST(V3World_PoliticalManagerTests, LandlessNationsNobodyCanReleaseStandOnlyForNeoCultures)
{
	auto [politicalManager, clayManager, countryMapper] = prepSecessionWorld();
	auto data = prepSourceData(clayManager);
	data.cultureMapper.loadColonialRules("TestFiles/configurables/colonial_regions.txt");
	const auto& neoCulture = data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture1", "", "STATE_TEST_LAND1", "", true);
	ASSERT_TRUE(neoCulture);
	ASSERT_TRUE(data.cultureMapper.isNeoCulture(*neoCulture));
	settle(clayManager, "STATE_TEST_LAND1", {*neoCulture}, {V3::Pop(*neoCulture, "catholic", "peasants", 100)});
	settle(clayManager, "STATE_TEST_LAND2", {"icelandic"}, {V3::Pop("icelandic", "protestant", "peasants", 100)});
	settle(clayManager, "STATE_TEST_LAND3", {"danish"}, {V3::Pop("danish", "protestant", "peasants", 100)});
	settle(clayManager, "STATE_TEST_LAND4", {"swedish"}, {V3::Pop("swedish", "protestant", "peasants", 100)});
	addNation(politicalManager, "SCA", "icelandic", "recognized"); // no land, no cores, and not on the game's list.
	addNation(politicalManager, "COL", *neoCulture, "colonial");
	addNation(politicalManager, "DEN", "danish", "recognized");
	politicalManager.getCountries().at("DEN")->addSubState(std::make_shared<V3::SubState>());
	addNation(politicalManager, "SWE", "swedish", "recognized");
	politicalManager.getCountries().at("SWE")->addUnownedCoreSubState(std::make_shared<V3::SubState>());

	foundSecessionNations(politicalManager, clayManager, data.cultureMapper);

	ASSERT_EQ(5, politicalManager.getCountries().size());
	const auto& iceland = politicalManager.getCountries().at("X00");
	EXPECT_THAT(iceland->getProcessedData().cultures, testing::ElementsAre("icelandic"));
	EXPECT_EQ("STATE_TEST_LAND2", iceland->getProcessedData().capitalStateName);
	EXPECT_THAT(politicalManager.getCountries().at("SCA")->getProcessedData().cultures, testing::ElementsAre("icelandic")); // stays as it was.
}

TEST(V3World_PoliticalManagerTests, SecessionNationsOutsideRecognizedRegionsAreUnrecognizedEvenIfSettlers)
{
	auto [politicalManager, clayManager, countryMapper] = prepSecessionWorld();
	settle(clayManager,
		 "STATE_TEST_LAND4",
		 {"neo-usa_north_colony-german_group"},
		 {V3::Pop("neo-usa_north_colony-german_group", "protestant", "peasants", 100)});

	foundSecessionNations(politicalManager, clayManager);

	ASSERT_EQ(1, politicalManager.getCountries().size());
	EXPECT_EQ("unrecognized", politicalManager.getCountries().at("X00")->getProcessedData().type); // region_c.
}

TEST(V3World_PoliticalManagerTests, DeadCountriesLendTheirTagsAndNamesWhenTheirCultureBecameOursAlone)
{
	auto [politicalManager, clayManager, countryMapper] = prepSecessionWorld("link = { eu5 = POL vic3 = POL } link = { eu5 = BOH vic3 = BOH }");
	settle(clayManager, "STATE_TEST_LAND1", {"polish"}, {V3::Pop("polish", "catholic", "peasants", 100)});
	settle(clayManager, "STATE_TEST_3", {"mexican"}, {V3::Pop("mexican", "catholic", "peasants", 100)});
	settle(clayManager, "STATE_TEST_LAND3", {"czech"}, {V3::Pop("czech", "catholic", "peasants", 100)});
	settle(clayManager, "STATE_TEST_4", {"sorbian"}, {V3::Pop("sorbian", "catholic", "peasants", 100)});
	addNation(politicalManager, "BOH", "bohemian", "recognized"); // a vanilla nation nobody took, speaking for its own culture.
	const auto saxony = std::make_shared<EU5::Country>("SAX", 2);
	const auto& saxonTag = countryMapper->assignV3TagToEU5Country(saxony); // a living Saxony.

	// culture1 became polish, culture2 spanish at home and mexican in STATE_TEST_3, culture3 czech and culture4 sorbian.
	auto data = prepSourceData(clayManager,
		 "link = { vic3 = polish eu5 = culture1 } link = { vic3 = mexican eu5 = culture2 region = STATE_TEST_3 } link = { vic3 = spanish eu5 = culture2 } "
		 "link = { vic3 = czech eu5 = culture3 } link = { vic3 = sorbian eu5 = culture4 }");
	EXPECT_EQ("polish", data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture1", "catholic", "STATE_TEST_LAND1", ""));
	EXPECT_EQ("mexican", data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture2", "catholic", "STATE_TEST_3", ""));
	EXPECT_EQ("spanish", data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture2", "catholic", "STATE_TEST_LAND3", ""));
	EXPECT_EQ("czech", data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture3", "catholic", "STATE_TEST_LAND3", ""));
	EXPECT_EQ("sorbian", data.cultureMapper.cultureMatch(clayManager, data.cultureLoader, data.religionLoader, "culture4", "catholic", "STATE_TEST_4", ""));

	const std::map<std::string, std::shared_ptr<EU5::Country>> deadCountries = {{"BOH", prepDeadCountry("BOH", "culture3", "rank_kingdom", "Bohemia")},
		 {"CRD", prepDeadCountry("CRD", "culture2", "rank_kingdom", "Cordoba")},
		 {"MAZ", prepDeadCountry("MAZ", "culture1", "rank_duchy", "Masovia")},
		 {"PLC", prepDeadCountry("PLC", "culture1", "rank_empire", "")},
		 {"POL", prepDeadCountry("POL", "culture1", "rank_kingdom", "Poland")},
		 {"SAX", prepDeadCountry("SAX", "culture4", "rank_duchy", "Old Saxony")}};

	const auto log = foundSecessionNations(politicalManager, clayManager, data.cultureMapper, deadCountries);

	// The polish rise as Poland, the grandest named one, under its own tag.
	const auto& poland = politicalManager.getCountries().at("POL");
	EXPECT_THAT(poland->getProcessedData().cultures, testing::ElementsAre("polish"));
	EXPECT_EQ("Poland", poland->getName("english"));
	EXPECT_EQ(commonItems::Color(std::array{220, 20, 60}), *poland->getProcessedData().color);
	EXPECT_EQ("POL", countryMapper->getV3Tag("POL"));

	// The czech are Bohemia by name, but BOH is the vanilla bohemians' still, so a new tag, and EU5's BOH is linked to that.
	const auto& czechTag = countryMapper->getV3Tag("BOH");
	ASSERT_TRUE(czechTag);
	EXPECT_NE("BOH", *czechTag);
	EXPECT_EQ("Bohemia", politicalManager.getCountries().at(*czechTag)->getName("english"));
	EXPECT_THAT(politicalManager.getCountries().at("BOH")->getProcessedData().cultures, testing::ElementsAre("bohemian"));

	// The sorbs are Old Saxony by name, under a new tag: SAX's mapping belongs to the living Saxony.
	EXPECT_EQ(saxonTag, countryMapper->getV3Tag("SAX"));
	const auto sorbs = std::ranges::find_if(politicalManager.getCountries(), [](const auto& entry) {
		return entry.second->getProcessedData().cultures.contains("sorbian");
	});
	ASSERT_NE(politicalManager.getCountries().end(), sorbs);
	EXPECT_NE(saxonTag, sorbs->first);
	EXPECT_EQ("Old Saxony", sorbs->second->getName("english"));

	// Nothing for the mexicans: culture2 became spanish too.
	const auto mexicans = std::ranges::find_if(politicalManager.getCountries(), [](const auto& entry) {
		return entry.second->getProcessedData().cultures.contains("mexican");
	});
	ASSERT_NE(politicalManager.getCountries().end(), mexicans);
	EXPECT_EQ("STATE_TEST_3", mexicans->second->getName("english"));

	EXPECT_THAT(log, testing::HasSubstr("[INFO] <> Founded 4 nations, 3 of them after a dead EU5 country."));
}

TEST(V3World_PoliticalManagerTests, StatesNearTheCapitalAreIncorporatedAndFarOnesOnlyIfTheirPeopleAreWelcome)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();

	// GA2 rules from STATE_TEST_LAND1 in region_a, and STATE_TEST_LAND2 is in region_a too.
	// GA9 rules from region_a as well, but its only state, STATE_TEST_LAND4, is far off in region_c and GA9 welcomes nobody.
	for (const auto& tag: {"GA2", "GA9"})
	{
		auto data = politicalManager.getCountry(tag)->getProcessedData();
		data.capitalStateName = "STATE_TEST_LAND1";
		data.cultures = {"nobody"};
		data.discriminationLevel = V3::ProcessedData::DISCRIMINATION_LEVEL::Ethnostate;
		politicalManager.getCountry(tag)->setProcessedData(data);
	}

	mappers::CultureMapper cultureMapper;
	politicalManager.incorporateStates(cultureMapper, clayManager);

	for (const auto& subState: politicalManager.getCountry("GA2")->getSubStates())
		EXPECT_TRUE(subState->isIncorporated()) << subState->getHomeStateName();
	ASSERT_EQ(1, politicalManager.getCountry("GA9")->getSubStates().size());
	EXPECT_FALSE(politicalManager.getCountry("GA9")->getSubStates()[0]->isIncorporated());
}

TEST(V3World_PoliticalManagerTests, ColonialNationsClaimTheDecentralizedLandAroundThem)
{
	auto [politicalManager, popManager, clayManager] = prepManagers();

	// GA2 is a colonial nation with its capital in STATE_TEST_LAND1. GA9 is the decentralized locals of STATE_TEST_LAND4, also in GA2's way.
	auto ga2 = politicalManager.getCountry("GA2");
	auto data = ga2->getProcessedData();
	data.type = "colonial";
	data.capitalStateName = "STATE_TEST_LAND1";
	ga2->setProcessedData(data);
	auto ga9 = politicalManager.getCountry("GA9");
	data = ga9->getProcessedData();
	data.type = "decentralized";
	ga9->setProcessedData(data);

	politicalManager.distributeColonialClaims(clayManager);

	// Everything in GA2's home region is its manifest destiny.
	for (const auto& subState: ga2->getSubStates())
		EXPECT_TRUE(subState->getClaims().contains("GA2")) << subState->getHomeStateName();
	// GA2 has no presence in STATE_TEST_LAND4, so the locals there are left alone.
	EXPECT_FALSE(ga9->getSubStates()[0]->getClaims().contains("GA2"));
}

TEST(V3World_PoliticalManagerTests, ColonialNationsTakeColonialTagsOfTheirCapitals)
{
	// Castile's colony in British Columbia came with a dynamic EU5 tag and got a generated Vic3 one. It should be Columbia (COL).
	// Its sister colony elsewhere has no rule and keeps what it got. Castile itself is no colony, wherever its capital.
	const auto cas = std::make_shared<EU5::Country>("CAS", 1);
	const auto colony = std::make_shared<EU5::Country>("AAA56", 2);
	colony->setOverlord("CAS", "colonial_nation");
	const auto otherColony = std::make_shared<EU5::Country>("AAA57", 3);
	otherColony->setOverlord("CAS", "colonial_nation");

	std::stringstream rules("link = { eu5 = CAS vic3 = CAS }");
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules(rules);
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.loadColonialTagMapperRules("TestFiles/configurables/colonial_tags.txt");
	politicalManager.importEU5Countries({{"CAS", cas}, {"AAA56", colony}, {"AAA57", otherColony}});

	const std::map<std::string, std::string> capitals = {{"CAS", "STATE_BRITISH_COLUMBIA"}, {"AAA56", "STATE_BRITISH_COLUMBIA"}, {"AAA57", "STATE_NOWHERE"}};
	for (const auto& country: politicalManager.getCountries() | std::views::values)
	{
		V3::ProcessedData data;
		data.capitalStateName = capitals.at(country->getSourceCountry()->getTag());
		country->setProcessedData(data);
		country->addSubState(std::make_shared<V3::SubState>());
	}
	const auto otherColonyTag = *countryMapper->getV3Tag("AAA57");

	politicalManager.attemptColonialTagReplacement({}, {});

	ASSERT_TRUE(politicalManager.getCountry("COL"));
	EXPECT_EQ("AAA56", politicalManager.getCountry("COL")->getSourceCountry()->getTag());
	EXPECT_EQ("COL", *countryMapper->getV3Tag("AAA56"));
	EXPECT_EQ("CAS", politicalManager.getCountry("CAS")->getSourceCountry()->getTag());
	EXPECT_EQ("AAA57", politicalManager.getCountry(otherColonyTag)->getSourceCountry()->getTag());
	EXPECT_EQ(3, politicalManager.getCountries().size());
}

TEST(V3World_PoliticalManagerTests, BiggerColoniesPickColonialTagsFirstAndOthersTakeTheNextFit)
{
	// Three colonies around Lima. North Peru (NPU) is the first rule for it and Peru (PEU) the second. The biggest gets NPU, the next PEU,
	// and the smallest keeps its generated tag - whatever the order of their tags.
	const auto cas = std::make_shared<EU5::Country>("CAS", 1);
	const auto small = std::make_shared<EU5::Country>("AAA01", 2);
	const auto big = std::make_shared<EU5::Country>("AAA02", 3);
	const auto medium = std::make_shared<EU5::Country>("AAA03", 4);
	for (const auto& colony: {small, big, medium})
		colony->setOverlord("CAS", "colonial_nation");

	std::stringstream rules("link = { eu5 = CAS vic3 = CAS }");
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules(rules);
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.loadColonialTagMapperRules("TestFiles/configurables/colonial_tags.txt");
	politicalManager.importEU5Countries({{"CAS", cas}, {"AAA01", small}, {"AAA02", big}, {"AAA03", medium}});

	const std::map<std::string, int> sizes = {{"CAS", 1}, {"AAA01", 1}, {"AAA02", 3}, {"AAA03", 2}};
	for (const auto& country: politicalManager.getCountries() | std::views::values)
	{
		V3::ProcessedData data;
		data.capitalStateName = country->getSourceCountry()->getTag() == "CAS" ? "STATE_CASTILE" : "STATE_LIMA";
		country->setProcessedData(data);
		for (auto i = 0; i < sizes.at(country->getSourceCountry()->getTag()); ++i)
			country->addSubState(std::make_shared<V3::SubState>());
	}
	const auto smallTag = *countryMapper->getV3Tag("AAA01");

	politicalManager.attemptColonialTagReplacement({}, {});

	ASSERT_TRUE(politicalManager.getCountry("NPU"));
	EXPECT_EQ("AAA02", politicalManager.getCountry("NPU")->getSourceCountry()->getTag());
	ASSERT_TRUE(politicalManager.getCountry("PEU"));
	EXPECT_EQ("AAA03", politicalManager.getCountry("PEU")->getSourceCountry()->getTag());
	EXPECT_EQ("AAA01", politicalManager.getCountry(smallTag)->getSourceCountry()->getTag());
}

TEST(V3World_PoliticalManagerTests, RenamedColoniesKeepTheirTagsAndTheirColonialTagWaitsForThem)
{
	// The same three colonies around Lima, but the player renamed the biggest one. It's no longer North Peru, so it keeps its generated
	// tag, and NPU is set aside for it, should it break free. The next biggest gets PEU, and the smallest keeps its generated tag.
	const auto cas = std::make_shared<EU5::Country>("CAS", 1);
	const auto small = std::make_shared<EU5::Country>("AAA01", 2);
	const auto big = std::make_shared<EU5::Country>("AAA02", 3);
	const auto medium = std::make_shared<EU5::Country>("AAA03", 4);
	for (const auto& colony: {small, big, medium})
		colony->setOverlord("CAS", "colonial_nation");
	big->setCustomName();

	std::stringstream rules("link = { eu5 = CAS vic3 = CAS }");
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules(rules);
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.loadColonialTagMapperRules("TestFiles/configurables/colonial_tags.txt");
	politicalManager.importEU5Countries({{"CAS", cas}, {"AAA01", small}, {"AAA02", big}, {"AAA03", medium}});

	const std::map<std::string, int> sizes = {{"CAS", 1}, {"AAA01", 1}, {"AAA02", 3}, {"AAA03", 2}};
	for (const auto& country: politicalManager.getCountries() | std::views::values)
	{
		V3::ProcessedData data;
		data.capitalStateName = country->getSourceCountry()->getTag() == "CAS" ? "STATE_CASTILE" : "STATE_LIMA";
		country->setProcessedData(data);
		for (auto i = 0; i < sizes.at(country->getSourceCountry()->getTag()); ++i)
			country->addSubState(std::make_shared<V3::SubState>());
	}
	const auto bigTag = *countryMapper->getV3Tag("AAA02");
	const auto smallTag = *countryMapper->getV3Tag("AAA01");

	politicalManager.attemptColonialTagReplacement({}, {});

	EXPECT_EQ("AAA02", politicalManager.getCountry(bigTag)->getSourceCountry()->getTag());
	EXPECT_FALSE(politicalManager.getCountry("NPU"));
	EXPECT_EQ(1, politicalManager.getColonialRenames().size());
	EXPECT_EQ("NPU", politicalManager.getColonialRenames().at(bigTag));
	ASSERT_TRUE(politicalManager.getCountry("PEU"));
	EXPECT_EQ("AAA03", politicalManager.getCountry("PEU")->getSourceCountry()->getTag());
	EXPECT_EQ("AAA01", politicalManager.getCountry(smallTag)->getSourceCountry()->getTag());
}

TEST(V3World_PoliticalManagerTests, MajorFormablesTakeInKinCulturesAndTheirNearbyHomelands)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();
	// LAND1-3 are the old lowlands region, TEST_4 is far away in region_c.
	clayManager.getStates().at("STATE_TEST_LAND1")->addHomeland("north_german");
	clayManager.getStates().at("STATE_TEST_LAND2")->addHomeland("north_german"); // GER uses culture states, so these two are its land.
	clayManager.getStates().at("STATE_TEST_LAND2")->addHomeland("frankish");	  // ours by heritage, living on our land.
	clayManager.getStates().at("STATE_TEST_LAND2")->addHomeland("wendish");		  // living on our land, but no kin of ours.
	const auto settle = [&clayManager](const std::string& stateName, const std::vector<V3::Pop>& pops) {
		const auto& state = clayManager.getStates().at(stateName);
		const auto subState = std::make_shared<V3::SubState>(state, V3::ProvinceMap{});
		V3::SubStatePops subStatePops;
		subStatePops.setPops(pops);
		subState->setSubStatePops(subStatePops);
		state->addSubState(subState);
	};
	settle("STATE_TEST_LAND3", {V3::Pop("frankish", "", "", 60), V3::Pop("wendish", "", "", 40)}); // next door and mostly ours, so ours now.
	settle("STATE_TEST_4", {V3::Pop("frankish", "", "", 100)});												  // overseas, stays out.
	clayManager.getStates().at("STATE_TEST_4")->addHomeland("saxon");										  // kin, but nowhere near us.

	mappers::CultureMapper cultureMapper;
	std::map<std::string, mappers::CultureDef> cultureDefs;
	cultureDefs["north_german"] = mappers::CultureDef{.name = "north_german", .heritage = "heritage_germanic", .skipExport = true};
	cultureDefs["frankish"] = mappers::CultureDef{.name = "frankish", .heritage = "heritage_germanic"};
	cultureDefs["saxon"] = mappers::CultureDef{.name = "saxon", .heritage = "heritage_germanic"};
	cultureDefs["wendish"] = mappers::CultureDef{.name = "wendish", .heritage = "heritage_west_slavic"};
	cultureMapper.setV3CultureDefinitions(cultureDefs);

	V3::PoliticalManager politicalManager;
	politicalManager.loadMajorFormables(modFS);
	const auto germany = std::make_shared<V3::Country>();
	germany->setTag("GER");
	V3::ProcessedData data;
	data.cultures = {"north_german"};
	germany->setProcessedData(data);
	politicalManager.addCountry({"GER", germany});

	politicalManager.alterMajorFormables(clayManager, cultureMapper);

	const auto& formable = politicalManager.getMajorFormables().at("GER");
	EXPECT_THAT(formable.getAddedCultures(), testing::UnorderedElementsAre("frankish"));
	EXPECT_THAT(formable.getStates(), testing::UnorderedElementsAre("STATE_TEST_LAND1", "STATE_TEST_LAND2", "STATE_TEST_LAND3"));
	EXPECT_THAT(germany->getProcessedData().cultures, testing::UnorderedElementsAre("north_german", "frankish"));
	EXPECT_THAT(formable.getAlteredPossible(), testing::HasSubstr("cu:frankish"));
	EXPECT_TRUE(politicalManager.getMajorFormables().at("ITA").getStates().empty()); // no ITA country, no changes.
}
