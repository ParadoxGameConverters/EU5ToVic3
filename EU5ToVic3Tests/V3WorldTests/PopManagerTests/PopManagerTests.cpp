#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureDefinitionLoader/CultureDef.h"
#include "CultureMapper/CultureMapper.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <string_view>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

/*
	loc02_land - TA2 - 10 culture1/catholic peasants  \  both map to x000003 (STATE_TEST_LAND1) and x000004 (STATE_TEST_LAND2)
	loc03_land - TA3 - 1 culture2/protestant peasant  /  TA2 wins the chunk.
	loc09_land - TA9 - 1 culture3/anglican peasant       maps to x000008 (STATE_TEST_LAND4)
	STATE_TEST_LAND3 has no EU5 owner and gets shoved.
*/
EU5::ProvinceManager prepLocations(const std::vector<EU5::Pop>& loc02Pops = {EU5::Pop("peasants", "culture1", "catholic", 10)})
{
	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(1, "loc01_sea");
	provinceManager.registerLocation(2, "loc02_land");
	provinceManager.registerLocation(3, "loc03_land");
	provinceManager.registerLocation(4, "loc04_wasteland");
	provinceManager.registerLocation(6, "loc06_lake");
	provinceManager.registerLocation(7, "loc07_land");
	provinceManager.registerLocation(8, "loc08_wasteland");
	provinceManager.registerLocation(9, "loc09_land");
	provinceManager.registerLocation(10, "loc10_land");

	std::stringstream locationStream;
	locationStream << "locations = { 1 = {} 2 = {} 3 = {} 4 = {} 7 = {} 8 = {} 9 = {} 10 = {} }\n";
	provinceManager.loadProvinces(locationStream);

	const auto& locations = provinceManager.getAllLocations();
	locations.at("loc01_sea")->setSea();
	locations.at("loc02_land")->setOwnerTag("TA2");
	locations.at("loc02_land")->setPops(loc02Pops);
	locations.at("loc03_land")->setOwnerTag("TA3");
	locations.at("loc03_land")->addPop(EU5::Pop("peasants", "culture2", "protestant", 1));
	locations.at("loc09_land")->setOwnerTag("TA9");
	locations.at("loc09_land")->addPop(EU5::Pop("peasants", "culture3", "anglican", 1));

	return provinceManager;
}

std::tuple<V3::ClayManager, V3::PoliticalManager> prepManagers(const EU5::ProvinceManager& provinceManager)
{
	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings("TestFiles/configurables/province_mappings_chunks.txt");

	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	clayManager.generateChunks(provinceMapper, provinceManager);

	const auto ta2 = std::make_shared<EU5::Country>("TA2", 2);
	const auto ta3 = std::make_shared<EU5::Country>("TA3", 3);
	const auto ta9 = std::make_shared<EU5::Country>("TA9", 9);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries = {{"TA2", ta2}, {"TA3", ta3}, {"TA9", ta9}};
	clayManager.unDisputeChunkOwnership(countries);
	clayManager.splitChunksIntoSubStates();

	auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(countries);
	clayManager.assignSubStateOwnership(politicalManager.getCountries(), *countryMapper);

	return {clayManager, politicalManager};
}

void convertDemographics(const V3::PopManager& popManager,
	 const V3::ClayManager& clayManager,
	 const std::string& cultureRules = {},
	 const std::string& religionRules = {})
{
	// EU5 knows culture1-4 and catholic/protestant/anglican. Without rules everyone passes through as themselves.
	const commonItems::Color::Factory colorFactory;
	EU5::CultureLoader cultureLoader;
	std::stringstream cultures("culture1 = {} culture2 = {} culture3 = {} culture4 = {}");
	cultureLoader.loadCultures(cultures, colorFactory);
	EU5::ReligionLoader religionLoader;
	std::stringstream religions("catholic = {} protestant = {} anglican = {}");
	religionLoader.loadReligions(religions, colorFactory);

	mappers::CultureMapper cultureMapper;
	std::stringstream cultureRuleStream(cultureRules);
	cultureMapper.loadMappingRules(cultureRuleStream);
	cultureMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	mappers::ReligionMapper religionMapper;
	std::stringstream religionRuleStream(religionRules);
	religionMapper.loadMappingRules(religionRuleStream);
	religionMapper.expandReligionMappings(religionLoader.getAllReligions());

	popManager.convertDemographics(clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader);
}

std::tuple<V3::PopManager, V3::PoliticalManager, V3::ClayManager> prepPopManager(const EU5::ProvinceManager& provinceManager = prepLocations())
{
	auto [clayManager, politicalManager] = prepManagers(provinceManager);

	V3::PopManager popManager;
	popManager.initializeVanillaPops(modFS, 1.0);
	popManager.initializeDWPops(modFS, 1.0);
	convertDemographics(popManager, clayManager);
	clayManager.shoveRemainingProvincesIntoSubStates();
	politicalManager.generateDecentralizedCountries(clayManager, popManager);

	return std::tuple{popManager, politicalManager, clayManager};
}

const std::vector<V3::Pop>& getStatePops(const V3::ClayManager& clayManager, const std::string_view stateName)
{
	return clayManager.getStates().at(std::string(stateName))->getSubStates()[0]->getSubStatePops().getPops();
}
} // namespace

TEST(V3World_PopManagerTests, popManagerCanInitializeVanillaPopsAndPingThem)
{
	V3::PopManager popManager;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	popManager.initializeVanillaPops(modFS, 1.0);

	std::cout.rdbuf(cout_buffer);

	/*
	STATE_TEST_LAND1 - 600
	STATE_TEST_LAND2 - 3000
	STATE_TEST_LAND3 - 900
	STATE_TEST_LAND4 - 1000
	total: 5500
	*/

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] <> Vanilla had 5500 pops with population multiplier: 1)"));

	EXPECT_FALSE(popManager.getVanillaSubStatePops("STATE_NONSENSE", "AAA"));
	EXPECT_FALSE(popManager.getVanillaSubStatePops("STATE_TEST_LAND1", "NONSENSE"));
	ASSERT_TRUE(popManager.getVanillaSubStatePops("STATE_TEST_LAND1", "AAA"));

	const auto& subPops = popManager.getVanillaSubStatePops("STATE_TEST_LAND1", "AAA");
	EXPECT_EQ(600, subPops->getPopCount());
	EXPECT_EQ("ashkenazi", popManager.getDominantVanillaCulture("STATE_TEST_LAND1"));	// 300 pops
	EXPECT_EQ("noreligion", popManager.getDominantVanillaReligion("STATE_TEST_LAND1")); // none have set religion.
}

TEST(V3World_PopManagerTests, popManagerCanInitializeDWPopsAndPingThem)
{
	V3::PopManager popManager;
	popManager.initializeDWPops(modFS, 2.0);

	ASSERT_TRUE(popManager.getDWSubStatePops("STATE_TEST_LAND3", "CCC"));
	EXPECT_EQ(1800, popManager.getDWSubStatePops("STATE_TEST_LAND3", "CCC")->getPopCount());
	EXPECT_EQ("swedish", popManager.getDominantDWCulture("STATE_TEST_LAND3"));
	EXPECT_EQ("noculture", popManager.getDominantDWCulture("STATE_NONSENSE"));
	EXPECT_EQ("noreligion", popManager.getDominantDWReligion("STATE_NONSENSE"));
}

TEST(V3World_PopManagerTests, popManagerCanConvertDemographics)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();

	ASSERT_EQ(7, clayManager.getSubStates().size());		 // 3 imported, 4 shoved (LAND3 and the other test states).
	const auto& substate1 = clayManager.getSubStates()[0]; // 2 demos inside, from loc02 & loc03
	ASSERT_EQ(2, substate1->getDemographics().size());
	const auto& s1demo1 = substate1->getDemographics()[0];
	const auto& s1demo2 = substate1->getDemographics()[1];
	EXPECT_EQ("culture1", s1demo1.culture); // no culture rules, so everyone passes through as themselves.
	EXPECT_EQ("culture2", s1demo2.culture);
	EXPECT_EQ("catholic", s1demo1.religion);
	EXPECT_EQ("protestant", s1demo2.religion);
	EXPECT_DOUBLE_EQ(5, s1demo1.upperRatio); // half of loc02's 10 people
	EXPECT_DOUBLE_EQ(0.5, s1demo2.upperRatio);

	const auto& substate3 = clayManager.getSubStates()[2]; // single demo inside, from loc09.
	ASSERT_EQ(1, substate3->getDemographics().size());
	EXPECT_EQ("culture3", substate3->getDemographics()[0].culture);
	EXPECT_EQ("anglican", substate3->getDemographics()[0].religion);
}

TEST(V3World_PopManagerTests, popManagerMapsDemographicsThroughCultureAndReligionMappers)
{
	auto [clayManager, politicalManager] = prepManagers(prepLocations());
	V3::PopManager popManager;
	popManager.initializeVanillaPops(modFS, 1.0);
	convertDemographics(popManager,
		 clayManager,
		 "link = { vic3 = vculture1 eu5 = culture1 } link = { vic3 = vculture2 eu5 = culture2 }",
		 "link = { vic3 = protestant eu5 = anglican }");

	const auto& substate1 = clayManager.getSubStates()[0];
	ASSERT_EQ(2, substate1->getDemographics().size());
	EXPECT_EQ("vculture1", substate1->getDemographics()[0].culture);
	EXPECT_EQ("catholic", substate1->getDemographics()[0].religion);
	EXPECT_EQ("vculture2", substate1->getDemographics()[1].culture);
	EXPECT_EQ("protestant", substate1->getDemographics()[1].religion);
	// Source pops are mapped too, as these are what save population mode makes pops from.
	EXPECT_EQ("vculture1", substate1->getSourcePops()[0].getCulture());

	// culture3 has no rule and passes through, anglicans become protestants.
	const auto& substate3 = clayManager.getSubStates()[2];
	ASSERT_EQ(1, substate3->getDemographics().size());
	EXPECT_EQ("culture3", substate3->getDemographics()[0].culture);
	EXPECT_EQ("protestant", substate3->getDemographics()[0].religion);
}

TEST(V3World_PopManagerTests, popManagerCanGenerateSavePops)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();

	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	/*
		loc02_land - 10000 culture1/catholic, split between LAND1 and LAND2
		loc03_land - 1000 culture2/protestant, split between LAND1 and LAND2
		loc09_land - 1000 culture3/anglican, all to LAND4
		STATE_TEST_LAND3 - shoved, gets 900 DW swedes.
	*/

	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(2, land1.size());
	EXPECT_EQ(V3::Pop("culture1", "catholic", "", 0), land1[0]);
	EXPECT_EQ(5000, land1[0].getSize());
	EXPECT_EQ(V3::Pop("culture2", "protestant", "", 0), land1[1]);
	EXPECT_EQ(500, land1[1].getSize());

	const auto& land2 = getStatePops(clayManager, "STATE_TEST_LAND2");
	ASSERT_EQ(2, land2.size());
	EXPECT_EQ(5000, land2[0].getSize());
	EXPECT_EQ(500, land2[1].getSize());

	const auto& land3 = getStatePops(clayManager, "STATE_TEST_LAND3");
	ASSERT_EQ(1, land3.size());
	EXPECT_EQ(V3::Pop("swedish", "", "", 0), land3[0]); // DW demo
	EXPECT_EQ(900, land3[0].getSize());

	const auto& land4 = getStatePops(clayManager, "STATE_TEST_LAND4");
	ASSERT_EQ(1, land4.size());
	EXPECT_EQ(V3::Pop("culture3", "anglican", "", 0), land4[0]);
	EXPECT_EQ(1000, land4[0].getSize());
}

TEST(V3World_PopManagerTests, savePopsConserveEU5Population)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();

	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	// 12 thousand EU5 people went in, and 12 thousand come out, regardless of how they were split. Plus 900 DW swedes in LAND3.
	EXPECT_EQ(12000,
		 clayManager.getStates().at("STATE_TEST_LAND1")->getStatePopCount() + clayManager.getStates().at("STATE_TEST_LAND2")->getStatePopCount() +
			  clayManager.getStates().at("STATE_TEST_LAND4")->getStatePopCount());
	EXPECT_EQ(900, clayManager.getStates().at("STATE_TEST_LAND3")->getStatePopCount());
}

TEST(V3World_PopManagerTests, savePopsHonorPopulationMultiplier)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();

	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 2.0);

	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(2, land1.size());
	EXPECT_EQ(10000, land1[0].getSize());
	EXPECT_EQ(1000, land1[1].getSize());
	EXPECT_EQ(2000, getStatePops(clayManager, "STATE_TEST_LAND4")[0].getSize());
}

TEST(V3World_PopManagerTests, saveSlavesStaySlaves)
{
	auto [popManager, politicalManager, clayManager] =
		 prepPopManager(prepLocations({EU5::Pop("peasants", "culture1", "catholic", 8), EU5::Pop("slaves", "culture4", "catholic", 2)}));

	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(3, land1.size());
	EXPECT_EQ(V3::Pop("culture1", "catholic", "", 0), land1[0]);
	EXPECT_EQ(4000, land1[0].getSize());
	EXPECT_EQ(V3::Pop("culture2", "protestant", "", 0), land1[1]);
	EXPECT_EQ(V3::Pop("culture4", "catholic", "slaves", 0), land1[2]);
	EXPECT_EQ(1000, land1[2].getSize());
}

TEST(V3World_PopManagerTests, saveGarbagePopsAreSterilized)
{
	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	auto [popManager, politicalManager, clayManager] = prepPopManager(prepLocations(
		 {EU5::Pop("peasants", "culture1", "catholic", 8), EU5::Pop("peasants", "", "catholic", 2), EU5::Pop("nobles", "culture1", "catholic", -1)}));
	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	std::cout.rdbuf(cout_buffer);

	// We see the complaints twice: loc02 is split between two states.
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location loc02_land has a pop with invalid culture "", substituting culture1.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location loc02_land has a culture1/catholic pop of size -0.5. Dropping it.)"));
	// And once more, counted, at the end.
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 2 EU5 pops have an invalid culture. They took their location's, their owner's or their state's."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 2 EU5 pops have an impossible size. Dropped them."));

	// 8 + 2 culture1 people, halved.
	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(2, land1.size());
	EXPECT_EQ(V3::Pop("culture1", "catholic", "", 0), land1[0]);
	EXPECT_EQ(5000, land1[0].getSize());
}

TEST(V3World_PopManagerTests, saveSubstatesWithoutPeopleGetDWPops)
{
	// loc02 is an empty wasteland now. LAND1 and LAND2 still get loc03 people, so we empty loc03 too and see what happens.
	auto provinceManager = prepLocations({});
	provinceManager.getAllLocations().at("loc03_land")->setPops({});
	auto [popManager, politicalManager, clayManager] = prepPopManager(provinceManager);

	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	// Substates with no demographics are treated as shoved: Decentralized World pops, in DW colors.
	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(1, land1.size());
	EXPECT_EQ(V3::Pop("ashkenazi", "", "", 0), land1[0]);
	EXPECT_EQ(600, land1[0].getSize());
}

TEST(V3World_PopManagerTests, popManagerCanGenerateVanillaPops)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();

	popManager.generatePops(clayManager, Configuration::POPULATION::Vanilla, 1.0);

	/*
		STATE_TEST_LAND1 - 600 - goes to GA2 - split in 2 pops for its 2 demographics, 10:1
		STATE_TEST_LAND2 - 3000 - goes to GA2 - split in 2 pops for its 2 demographics, 10:1
		STATE_TEST_LAND3 - 900 - goes to shoved X01 substate with vanilla demo
		STATE_TEST_LAND4 - 1000 - goes to GA9 - single pop for single demo
		total: 5500
	*/

	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(2, land1.size());
	EXPECT_EQ(V3::Pop("culture1", "catholic", "", 0), land1[0]);
	EXPECT_EQ(545, land1[0].getSize()); // 545 = 10/11 * 600
	EXPECT_EQ(V3::Pop("culture2", "protestant", "", 0), land1[1]);
	EXPECT_EQ(55, land1[1].getSize()); // 55 = 1/11 * 600

	const auto& land2 = getStatePops(clayManager, "STATE_TEST_LAND2");
	ASSERT_EQ(2, land2.size());
	EXPECT_EQ(2727, land2[0].getSize()); // 2727 = 10/11 * 3000
	EXPECT_EQ(273, land2[1].getSize());	 // 273 = 1/11 * 3000

	const auto& land3 = getStatePops(clayManager, "STATE_TEST_LAND3");
	EXPECT_EQ(V3::Pop("swedish", "", "", 0), land3[0]); // vanilla demo
	EXPECT_EQ(900, land3[0].getSize());

	const auto& land4 = getStatePops(clayManager, "STATE_TEST_LAND4");
	EXPECT_EQ(V3::Pop("culture3", "anglican", "", 0), land4[0]);
	EXPECT_EQ(1000, land4[0].getSize());
}

TEST(V3World_PopManagerTests, vanillaMinoritiesPersistAmongEU5People)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();
	mappers::CultureDef swedish;
	swedish.religion = "lutheran";
	mappers::CultureDef finnish;
	finnish.religion = "lutheran";
	mappers::CultureDef ashkenazi;
	ashkenazi.religion = "jewish";
	popManager.injectReligionsIntoVanillaPops({{"swedish", swedish}, {"finnish", finnish}, {"ashkenazi", ashkenazi}});
	popManager.loadMinorityPopRules("TestFiles/configurables/minority_pops.txt"); // jewish of any culture, finnish of any religion

	popManager.generatePops(clayManager, Configuration::POPULATION::Vanilla, 1.0);

	// STATE_TEST_LAND1 has 600 people: 100 swedish, 200 finnish, 300 ashkenazi. EU5 people take the place of swedish only.
	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(4, land1.size());
	EXPECT_EQ(V3::Pop("culture1", "catholic", "", 0), land1[0]);
	EXPECT_EQ(91, land1[0].getSize()); // 91 = 10/11 * 100
	EXPECT_EQ(V3::Pop("culture2", "protestant", "", 0), land1[1]);
	EXPECT_EQ(9, land1[1].getSize());									// 9 = 1/11 * 100
	EXPECT_EQ(V3::Pop("finnish", "catholic", "", 0), land1[2]); // took the dominant religion
	EXPECT_EQ(200, land1[2].getSize());
	EXPECT_EQ(V3::Pop("culture1", "jewish", "", 0), land1[3]); // took the dominant culture
	EXPECT_EQ(300, land1[3].getSize());

	// Nobody got lost or counted twice.
	EXPECT_EQ(600, clayManager.getStates().at("STATE_TEST_LAND1")->getStatePopCount());
	EXPECT_EQ(3000, clayManager.getStates().at("STATE_TEST_LAND2")->getStatePopCount());
}

TEST(V3World_PopManagerTests, vanillaPopsIgnoreEU5Sizes)
{
	// Ten times as many EU5 people change nothing in vanilla mode - only the colors matter.
	auto [popManager, politicalManager, clayManager] = prepPopManager(prepLocations({EU5::Pop("peasants", "culture1", "catholic", 100)}));

	popManager.generatePops(clayManager, Configuration::POPULATION::Vanilla, 1.0);

	EXPECT_EQ(600, clayManager.getStates().at("STATE_TEST_LAND1")->getStatePopCount());
	EXPECT_EQ(3000, clayManager.getStates().at("STATE_TEST_LAND2")->getStatePopCount());
}

TEST(V3World_PopManagerTests, popManagerCanGenerateHomelands)
{
	auto [popManager, politicalManager, clayManager] = prepPopManager();
	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	popManager.applyHomeLands(clayManager);

	EXPECT_THAT(clayManager.getStates().at("STATE_TEST_LAND1")->getHomelands(), testing::UnorderedElementsAre("culture1"));
	EXPECT_THAT(clayManager.getStates().at("STATE_TEST_LAND2")->getHomelands(), testing::UnorderedElementsAre("culture1"));
	EXPECT_THAT(clayManager.getStates().at("STATE_TEST_LAND3")->getHomelands(), testing::UnorderedElementsAre("swedish"));
	EXPECT_THAT(clayManager.getStates().at("STATE_TEST_LAND4")->getHomelands(), testing::UnorderedElementsAre("culture3"));
}

TEST(V3World_PopManagerTests, slavesGoFreeWhereSlaveryIsBanned)
{
	auto [popManager, politicalManager, clayManager] =
		 prepPopManager(prepLocations({EU5::Pop("peasants", "culture1", "catholic", 8), EU5::Pop("slaves", "culture4", "catholic", 2)}));
	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);

	// STATE_TEST_LAND1 belongs to GA2, which banned slavery.
	const auto& owner = clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates()[0]->getOwner();
	ASSERT_TRUE(owner);
	auto data = owner->getProcessedData();
	data.laws.emplace("law_slavery_banned");
	owner->setProcessedData(data);

	popManager.liberateSlaves(politicalManager);

	const auto& land1 = getStatePops(clayManager, "STATE_TEST_LAND1");
	ASSERT_EQ(3, land1.size());
	EXPECT_EQ(V3::Pop("culture4", "catholic", "", 0), land1[2]); // free, the game will find them work.
	EXPECT_EQ(1000, land1[2].getSize());
}

TEST(V3World_PopManagerTests, saveSubstatesWhoseEU5PeopleComeToNobodyKeepTheirImportedPeople)
{
	// LAND4 is all loc09's, and loc09 has less than one EU5 person left, which makes no Vic3 pop at all (Za'gya in an 1828 save has
	// 0.001 thousand, split between five Vic3 provinces). Had the substate come with people of its own from vanilla or DW, it keeps
	// them, instead of a share of vanilla's state population.
	auto provinceManager = prepLocations();
	provinceManager.getAllLocations().at("loc09_land")->setPops({EU5::Pop("peasants", "culture3", "anglican", 0.0004)});
	auto [popManager, politicalManager, clayManager] = prepPopManager(provinceManager);
	const auto& subState = clayManager.getStates().at("STATE_TEST_LAND4")->getSubStates()[0];
	V3::SubStatePops imported;
	imported.addPop(V3::Pop("swedish", "", "", 700));
	subState->setSubStatePops(imported);
	subState->setAsideImportedPops();

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	popManager.generatePops(clayManager, Configuration::POPULATION::Save, 1.0);
	std::cout.rdbuf(cout_buffer);

	const auto& land4 = getStatePops(clayManager, "STATE_TEST_LAND4");
	ASSERT_EQ(1, land4.size());
	EXPECT_EQ(V3::Pop("swedish", "", "", 0), land4[0]);
	EXPECT_EQ(700, land4[0].getSize());
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("has no EU5 people")));
}
