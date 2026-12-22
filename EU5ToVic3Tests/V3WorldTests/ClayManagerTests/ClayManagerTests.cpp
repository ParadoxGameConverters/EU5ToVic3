#include "ClayManager/ClayManager.h"
#include "ClayManager/State/Chunk.h"
#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "Loaders/GeographicRegionLoader/GeographicRegion.h"
#include "Loaders/SuperRegionLoader/V3Region.h"
#include "Loaders/SuperRegionLoader/V3SuperRegion.h"
#include "ModLoader/ModLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

EU5::ProvinceManager prepLocations(const bool peopledWasteland = false)
{
	// The game knows of these locations. Note there is no loc05_unknown, and loc06_lake carries no save data.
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

	// Now link the data the linker would normally link.
	const auto& locations = provinceManager.getAllLocations();
	locations.at("loc01_sea")->setSea(); // sea, no ownership

	const auto& land2 = locations.at("loc02_land"); // substate TA-2&3
	land2->setOwnerTag("TA2");
	land2->addCore("TA2");
	land2->addCapital("TA2");
	land2->addPop(EU5::Pop("peasants", "culture1", "catholic", 10));

	const auto& land3 = locations.at("loc03_land"); // substate TA-2&3
	land3->setOwnerTag("TA3");
	land3->addCore("TA3");
	land3->addCapital("TA3");
	land3->addPop(EU5::Pop("peasants", "culture2", "protestant", 1));

	const auto& land9 = locations.at("loc09_land"); // substate TA-9
	land9->setOwnerTag("TA9");
	land9->addCore("TA9");
	land9->addCore("TA2");
	land9->addPop(EU5::Pop("peasants", "culture3", "anglican", 1));

	// Nobody owns loc04_wasteland, but someone may still live there - tribesmen in the hills.
	if (peopledWasteland)
		locations.at("loc04_wasteland")->addPop(EU5::Pop("tribesmen", "culture4", "shamanism", 3));

	return provinceManager;
}

std::map<std::string, std::shared_ptr<EU5::Country>> prepCountries()
{
	const auto ta2 = std::make_shared<EU5::Country>("TA2", 2);
	const auto ta3 = std::make_shared<EU5::Country>("TA3", 3);
	const auto ta9 = std::make_shared<EU5::Country>("TA9", 9);
	return {{"TA2", ta2}, {"TA3", ta3}, {"TA9", ta9}};
}

V3::ClayManager generateChunks(const bool peopledWasteland = false)
{
	const auto provinceManager = prepLocations(peopledWasteland);

	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings("TestFiles/configurables/province_mappings_chunks.txt");

	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	clayManager.generateChunks(provinceMapper, provinceManager);
	return clayManager;
}

V3::ClayManager distributeChunks(const bool peopledWasteland = false)
{
	auto clayManager = generateChunks(peopledWasteland);
	clayManager.unDisputeChunkOwnership(prepCountries());
	clayManager.splitChunksIntoSubStates();
	return clayManager;
}

std::tuple<V3::ClayManager, V3::PoliticalManager> assignSubStateOwnership(const bool peopledWasteland = false)
{
	auto clayManager = distributeChunks(peopledWasteland);
	auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("TestFiles/configurables/country_mappings.txt");
	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.initializeVanillaCountries(modFS, modFS);
	politicalManager.importEU5Countries(prepCountries());
	clayManager.assignSubStateOwnership(politicalManager.getCountries(), *countryMapper);

	V3::PopManager popManager;
	popManager.initializeVanillaPops(modFS, 1.0);
	popManager.initializeDWPops(modFS, 1.0);

	clayManager.injectVanillaSubStates(modFS, modFS, politicalManager, popManager);

	return {clayManager, politicalManager};
}
} // namespace

TEST(V3World_ClayManagerTests, clayManagerCanInitializeVanillaStates)
{
	V3::ClayManager clayManager;

	EXPECT_EQ(0, clayManager.getStates().size());

	clayManager.initializeVanillaStates(modFS);

	EXPECT_EQ(10, clayManager.getStates().size());
	EXPECT_TRUE(clayManager.getStates().contains("STATE_TEST_1"));
	EXPECT_TRUE(clayManager.getStates().contains("STATE_TEST_2"));
	EXPECT_TRUE(clayManager.getStates().contains("STATE_TEST_3"));
	EXPECT_TRUE(clayManager.getStates().contains("STATE_TEST_4"));
}

TEST(V3World_ClayManagerTests, clayManagerCanLoadTerrainsIntoStateProvinces)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);

	const auto& state1 = clayManager.getStates().at("STATE_TEST_LAKE");
	const auto& province1 = state1->getProvinces().at("xAABBCC");
	const auto& state2 = clayManager.getStates().at("STATE_TEST_2");
	const auto& province2 = state2->getProvinces().at("xDDEEFF");

	EXPECT_EQ("lakes", province1->getTerrain());
	EXPECT_EQ("ocean", province2->getTerrain());
}

TEST(V3World_ClayManagerTests, oceanProvincesGetFlaggedAsSeas)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);

	const auto& state1 = clayManager.getStates().at("STATE_TEST_LAKE");
	const auto& province1 = state1->getProvinces().at("xAABBCC");
	const auto& state2 = clayManager.getStates().at("STATE_TEST_2");
	const auto& province2 = state2->getProvinces().at("xDDEEFF");

	EXPECT_FALSE(province1->isSea());
	EXPECT_TRUE(province2->isSea());
}

TEST(V3World_ClayManagerTests, lakeProvincesGetFlaggedAsLakesandImpassables)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.loadTerrainsIntoProvinces(modFS);

	const auto& state1 = clayManager.getStates().at("STATE_TEST_LAKE");
	const auto& province1 = state1->getProvinces().at("xAABBCC");
	const auto& state2 = clayManager.getStates().at("STATE_TEST_2");
	const auto& province2 = state2->getProvinces().at("xDDEEFF");

	EXPECT_TRUE(province1->isLake());
	EXPECT_TRUE(province1->isImpassable());
	EXPECT_FALSE(province2->isLake());
	EXPECT_FALSE(province2->isImpassable());
}

TEST(V3World_ClayManagerTests, clayManagerComplainsForMissingProvinceTerrain)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	clayManager.loadTerrainsIntoProvinces(modFS);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Terrain for province x345678 cannot be found.)"));

	std::cout.rdbuf(cout_buffer);
}

TEST(V3World_ClayManagerTests, clayManagerCanInitializeSuperRegions)
{
	V3::ClayManager clayManager;

	EXPECT_EQ(0, clayManager.getSuperRegions().size());

	clayManager.initializeSuperRegions(modFS);

	EXPECT_EQ(2, clayManager.getSuperRegions().size());
	EXPECT_TRUE(clayManager.getSuperRegions().contains("test_1_strategic_regions"));
	EXPECT_TRUE(clayManager.getSuperRegions().contains("test_2_strategic_regions"));
}

TEST(V3World_ClayManagerTests, clayManagerCanLinkStatesToSuperRegions)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	const auto& superRegion1 = clayManager.getSuperRegions().at("test_1_strategic_regions");
	const auto& regionA = superRegion1->getRegions().at("region_a");
	const auto& states = regionA->getStates();

	EXPECT_EQ(4, states.size());

	const auto& state_test_1 = states.at("STATE_TEST_1");

	EXPECT_TRUE(state_test_1);
	EXPECT_EQ(3, state_test_1->getProvinces().size());
	EXPECT_TRUE(state_test_1->getProvinces().at("x445566")->isImpassable());
}

TEST(V3World_ClayManagerTests, clayManagerCanDetermineRegionValidity)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_TRUE(clayManager.regionIsValid("STATE_TEST_1"));					// state
	EXPECT_TRUE(clayManager.regionIsValid("region_a"));						// region
	EXPECT_TRUE(clayManager.regionIsValid("test_1_strategic_regions"));	// superregion
	EXPECT_FALSE(clayManager.regionIsValid("STATE_TEST_5"));					// does't exist
	EXPECT_FALSE(clayManager.regionIsValid("region_d"));						// does't exist
	EXPECT_FALSE(clayManager.regionIsValid("test_3_strategic_regions")); // does't exist
}

TEST(V3World_ClayManagerTests, clayManagerCanDetermineHierarchy)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "STATE_TEST_1"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "region_a"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "test_1_strategic_regions"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_1", "STATE_TEST_2"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_1", "region_b"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_1", "test_2_strategic_regions"));
}

TEST(V3World_ClayManagerTests, excessSuperRegionStatesInRegionsAreObjectedAndRemoved)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.loadStatesIntoSuperRegions();

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Attempting to assign state STATE_TEST_EXCESS which doesn't exist to region region_c!)"));

	std::cout.rdbuf(cout_buffer);

	const auto& region_c = clayManager.getSuperRegions().at("test_2_strategic_regions")->getRegions().at("region_c");

	EXPECT_FALSE(region_c->containsState("STATE_TEST_EXCESS"));
}

TEST(V3World_ClayManagerTests, clayManagerCanGenerateSaneChunks)
{
	auto clayManager = generateChunks();
	const auto& chunks = clayManager.getChunks();

	/*
	link = { eu5 = loc01_sea vic3 = x000001 vic3 = x000002 } #sea->seas // produces chunk 1
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces chunk 2
	link = { eu5 = loc04_wasteland vic3 = x000005 } #wasteland->land // produces wasteland-only chunk 3
	link = { eu5 = loc05_unknown vic3 = x000006 } #unknown->land // doesn't produce anything as loc05_unknown isn't a location
	link = { eu5 = loc06_lake eu5 = loc07_land vic3 = x000007 } #lake,land->lake // dropped because target lake is junk
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } #wasteland,land->land,lake // produces chunk 4, lake target dropped
	link = { eu5 = loc10_land } #land->nothing // produces nothing as there's no target.
	link = { vic3 = x000010 } #nothing->land // produces nothing as	there's no source.
	*/

	ASSERT_EQ(4, chunks.size());

	const auto& chunk1 = chunks[0]; // sea chunk loc01_sea->x1,x2
	const auto& chunk2 = chunks[1]; // land chunk, loc02_land,loc03_land->x3,x4
	const auto& chunk3 = chunks[2]; // wasteland chunk, loc04_wasteland->x5
	const auto& chunk4 = chunks[3]; // land chunk, loc09_land->x8

	EXPECT_TRUE(chunk1->getProvinces().contains("x000001"));
	EXPECT_TRUE(chunk1->getProvinces().contains("x000002"));
	EXPECT_EQ(2, chunk1->getProvinces().size());

	EXPECT_TRUE(chunk2->getProvinces().contains("x000003"));
	EXPECT_TRUE(chunk2->getProvinces().contains("x000004"));
	EXPECT_EQ(2, chunk2->getProvinces().size());

	EXPECT_TRUE(chunk3->getProvinces().contains("x000005"));
	EXPECT_EQ(1, chunk3->getProvinces().size());

	EXPECT_TRUE(chunk4->getProvinces().contains("x000008"));
	EXPECT_EQ(1, chunk4->getProvinces().size());
}

TEST(V3World_ClayManagerTests, clayManagerCanUndisputeChunkOwnership)
{
	auto clayManager = generateChunks();

	// Wee need some countries to link chunks to.
	const auto tag = std::make_shared<EU5::Country>("TA2", 2);
	const auto gat = std::make_shared<EU5::Country>("TA9", 9);
	std::map<std::string, std::shared_ptr<EU5::Country>> countries = {{"TA2", tag}, {"TA9", gat}};

	clayManager.unDisputeChunkOwnership(countries);
	const auto& chunks = clayManager.getChunks();

	/*
	link = { eu5 = loc01_sea vic3 = x000001 vic3 = x000002 } #sea->seas // produces chunk 1 - dropped since no owners
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces chunk 2 - goes to TA2 due to more people.
	link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land // produces chunk 3 - goes to noone since it's unowned.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # wasteland,land->land,lake // produces chunk 4, goes to TA9 since only
	owner.
	*/

	ASSERT_EQ(3, chunks.size());

	const auto& chunk1 = chunks[0]; // land chunk, loc02_land,loc03_land->x3,x4
	const auto& chunk2 = chunks[1]; // land chunk, loc04_wasteland->x5
	const auto& chunk3 = chunks[2]; // land chunk, loc09_land->x8

	ASSERT_TRUE(chunk1->getSourceOwnerTag());
	EXPECT_EQ("TA2", chunk1->getSourceOwnerTag());
	EXPECT_TRUE(chunk1->getProvinces().contains("x000003"));
	EXPECT_TRUE(chunk1->getProvinces().contains("x000004"));
	EXPECT_TRUE(chunk1->isCapital()); // Capital of owner, TA2. TA3 lost its capital.

	EXPECT_FALSE(chunk2->getSourceOwnerTag());
	EXPECT_TRUE(chunk2->getProvinces().contains("x000005"));
	EXPECT_FALSE(chunk2->isCapital());

	ASSERT_TRUE(chunk3->getSourceOwnerTag());
	EXPECT_EQ("TA9", chunk3->getSourceOwnerTag());
	EXPECT_TRUE(chunk3->getProvinces().contains("x000008"));
	EXPECT_FALSE(chunk3->isCapital()); // TA9 has a capital elsewhere.
}

TEST(V3World_ClayManagerTests, clayManagerResetsChunkOwnershipFromInvalidCountries)
{
	auto clayManager = generateChunks();

	// Wee need some countries to link chunks to.
	const auto ta9 = std::make_shared<EU5::Country>("TA9", 9);
	std::map<std::string, std::shared_ptr<EU5::Country>> countries = {{"TA9", ta9}};

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.unDisputeChunkOwnership(countries);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Chunk owner TA2 is invalid. Dropping chunk ownership.)"));

	std::cout.rdbuf(cout_buffer);

	const auto& chunks = clayManager.getChunks();

	/*
	link = { eu5 = loc01_sea vic3 = x000001 vic3 = x000002 } #sea->seas // produces chunk 1 - dropped since no owners
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces chunk 2 - goes to TA2 due to more people.
	link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land // produces chunk 3 - goes to noone since it's unowned.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # wasteland,land->land,lake // produces chunk 4, goes to TA9 since only
	owner.
	*/

	ASSERT_EQ(3, chunks.size());

	const auto& chunk1 = chunks[0]; // land chunk, loc02_land,loc03_land->x3,x4 // TA2 -> noone
	const auto& chunk2 = chunks[1]; // land chunk, loc04_wasteland->x5 // noone
	const auto& chunk3 = chunks[2]; // land chunk, loc09_land->x8 // TA9

	EXPECT_FALSE(chunk1->getSourceOwnerTag());
	EXPECT_TRUE(chunk1->getProvinces().contains("x000003"));
	EXPECT_TRUE(chunk1->getProvinces().contains("x000004"));

	EXPECT_FALSE(chunk2->getSourceOwnerTag());
	EXPECT_TRUE(chunk2->getProvinces().contains("x000005"));

	ASSERT_TRUE(chunk3->getSourceOwnerTag());
	EXPECT_EQ("TA9", chunk3->getSourceOwnerTag());
	EXPECT_TRUE(chunk3->getProvinces().contains("x000008"));
}

TEST(V3World_ClayManagerTests, clayManagerResetsChunkOwnershipFromInsaneCountries)
{
	auto clayManager = generateChunks();

	// Wee need some countries to link chunks to.
	const auto ta9 = std::make_shared<EU5::Country>("TA9", 9);
	std::map<std::string, std::shared_ptr<EU5::Country>> countries = {{"TA2", nullptr}, {"TA9", ta9}}; // TA2 is insane.

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.unDisputeChunkOwnership(countries);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Chunk owner TA2 is not initialized. Dropping chunk ownership.)"));

	std::cout.rdbuf(cout_buffer);

	const auto& chunks = clayManager.getChunks();

	/*
	link = { eu5 = loc01_sea vic3 = x000001 vic3 = x000002 } #sea->seas // produces chunk 1 - dropped since no owners
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces chunk 2 - goes to TA2 due to more people.
	link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land // produces chunk 3 - goes to noone since it's unowned.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # wasteland,land->land,lake // produces chunk 4, goes to TA9 since only
	owner.
	*/

	ASSERT_EQ(3, chunks.size());

	const auto& chunk1 = chunks[0]; // land chunk, loc02_land,loc03_land->x3,x4 // TA2 -> noone
	const auto& chunk2 = chunks[1]; // land chunk, loc04_wasteland->x5 // noone
	const auto& chunk3 = chunks[2]; // land chunk, loc09_land->x8 // TA9

	EXPECT_FALSE(chunk1->getSourceOwnerTag());
	EXPECT_TRUE(chunk1->getProvinces().contains("x000003"));
	EXPECT_TRUE(chunk1->getProvinces().contains("x000004"));

	EXPECT_FALSE(chunk2->getSourceOwnerTag());
	EXPECT_TRUE(chunk2->getProvinces().contains("x000005"));

	ASSERT_TRUE(chunk3->getSourceOwnerTag());
	EXPECT_EQ("TA9", chunk3->getSourceOwnerTag());
	EXPECT_TRUE(chunk3->getProvinces().contains("x000008"));
}

TEST(V3World_ClayManagerTests, clayManagerCanSplitSubstatesFromChunks)
{
	auto clayManager = distributeChunks();
	const auto& substates = clayManager.getSubStates();

	/*
	link = { eu5 = loc01_sea vic3 = x000001 vic3 = x000002 } #sea->seas // produces chunk 1 - dropped since no owners - no substate
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces substates 1 & 2 since x3 and x4 are in different states.
	link = { eu5 = loc04_wasteland vic3 = x000005 } # wasteland -> land // produces chunk 3 // produces substate 3 which has no owner
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # lake,land->land,lake // produces substate 4, with only x8 inside as x9 is a
	lake.
	*/

	ASSERT_EQ(4, substates.size());

	const auto& substate1 = substates[0];
	const auto& substate2 = substates[1];
	const auto& substate3 = substates[2];
	const auto& substate4 = substates[3];

	ASSERT_TRUE(substate1->getSourceOwnerTag());
	EXPECT_EQ("TA2", *substate1->getSourceOwnerTag());
	EXPECT_EQ(1, substate1->getProvinces().size());
	EXPECT_TRUE(substate1->getProvinces().contains("x000003"));
	EXPECT_EQ("STATE_TEST_LAND1", substate1->getHomeStateName());
	EXPECT_TRUE(substate1->isCapital()); // TA2->GA2 capital goes here since it has 50% share and this one is first.

	ASSERT_TRUE(substate2->getSourceOwnerTag());
	EXPECT_EQ("TA2", *substate2->getSourceOwnerTag());
	EXPECT_EQ(1, substate2->getProvinces().size());
	EXPECT_TRUE(substate2->getProvinces().contains("x000004"));
	EXPECT_EQ("STATE_TEST_LAND2", substate2->getHomeStateName());
	EXPECT_FALSE(substate2->isCapital()); // Capital already spent

	ASSERT_FALSE(substate3->getSourceOwnerTag());
	EXPECT_EQ(1, substate3->getProvinces().size());
	EXPECT_TRUE(substate3->getProvinces().contains("x000005"));
	EXPECT_EQ("STATE_TEST_LAND3", substate3->getHomeStateName());
	EXPECT_FALSE(substate3->isCapital()); // Capital never set

	ASSERT_TRUE(substate4->getSourceOwnerTag());
	EXPECT_EQ("TA9", *substate4->getSourceOwnerTag());
	EXPECT_EQ(1, substate4->getProvinces().size());
	EXPECT_TRUE(substate4->getProvinces().contains("x000008"));
	EXPECT_EQ("STATE_TEST_LAND4", substate4->getHomeStateName());
	EXPECT_FALSE(substate4->isCapital()); // Capital elsewhere
}

TEST(V3World_ClayManagerTests, clayManagerCanAssignSubStatesToCountries)
{
	auto [clayManager, polManager] = assignSubStateOwnership();
	const auto& substates = clayManager.getSubStates();

	/*
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces substates 1 & 2 for V3's GA2.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # lake,land->land,lake // produces substate 4, for V3's GA9.
	*/

	ASSERT_EQ(4, substates.size());

	const auto& substate1 = substates[0];
	const auto& substate2 = substates[1];
	const auto& substate3 = substates[2];
	// we're ignoring the 4th substate which is an imported one.

	ASSERT_TRUE(substate1->getSourceOwnerTag());
	EXPECT_EQ("TA2", substate1->getSourceOwnerTag());
	EXPECT_EQ(1, substate1->getProvinces().size());
	EXPECT_TRUE(substate1->getProvinces().contains("x000003"));
	EXPECT_EQ("STATE_TEST_LAND1", substate1->getHomeStateName());
	EXPECT_EQ("GA2", substate1->getOwnerTag());
	EXPECT_EQ("GA2", substate1->getOwner()->getTag());
	// linkback to this substate through getOwner() substates vector
	EXPECT_EQ("STATE_TEST_LAND1", substate1->getOwner()->getSubStates()[0]->getHomeStateName());
	// linkback through state's substate ownership vector
	EXPECT_EQ("GA2", substate1->getHomeState()->getSubStates()[0]->getOwnerTag());

	ASSERT_TRUE(substate2->getSourceOwnerTag());
	EXPECT_EQ("TA2", substate2->getSourceOwnerTag());
	EXPECT_EQ(1, substate2->getProvinces().size());
	EXPECT_TRUE(substate2->getProvinces().contains("x000004"));
	EXPECT_EQ("STATE_TEST_LAND2", substate2->getHomeStateName());
	EXPECT_EQ("GA2", substate2->getOwnerTag());
	EXPECT_EQ("GA2", substate2->getOwner()->getTag());
	// linkback to this substate through getOwner() substates vector
	EXPECT_EQ("STATE_TEST_LAND2", substate2->getOwner()->getSubStates()[1]->getHomeStateName());
	// linkback through state's substate ownership vector
	EXPECT_EQ("GA2", substate2->getHomeState()->getSubStates()[0]->getOwnerTag());

	ASSERT_TRUE(substate3->getSourceOwnerTag());
	EXPECT_EQ("TA9", substate3->getSourceOwnerTag());
	EXPECT_EQ(1, substate3->getProvinces().size());
	EXPECT_TRUE(substate3->getProvinces().contains("x000008"));
	EXPECT_EQ("STATE_TEST_LAND4", substate3->getHomeStateName());
	EXPECT_EQ("GA9", substate3->getOwnerTag());
	EXPECT_EQ("GA9", substate3->getOwner()->getTag());
	// linkback to this substate through getOwner() substates vector
	EXPECT_EQ("STATE_TEST_LAND4", substate3->getOwner()->getSubStates()[0]->getHomeStateName());
	// linkback through state's substate ownership vector
	EXPECT_EQ("GA9", substate3->getHomeState()->getSubStates()[0]->getOwnerTag());
}

TEST(V3World_ClayManagerTests, clayManagerCanAssignUnownedCoreSubStatesToOtherCountries)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	/*
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces substates 1 & 2 for V3's GA2.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # lake,land->land,lake // produces substate 4, for V3's GA9.
	TA2->GA2 - unowned core in loc09_land goes to STATE_TEST_LAND4
	TA3->X00 - dead core in loc03_land gets split to STATE_TEST_LAND1 and STATE_TEST_LAND2
	TA9->GA9 - no unowned cores
	*/

	const auto ga2 = polManager.getCountry("GA2");
	const auto x00 = polManager.getCountry("X00");
	const auto ga9 = polManager.getCountry("GA9");

	ASSERT_EQ(1, ga2->getUnownedCoreSubStates().size());
	EXPECT_EQ("STATE_TEST_LAND4", ga2->getUnownedCoreSubStates()[0]->getHomeStateName());
	ASSERT_EQ(2, x00->getUnownedCoreSubStates().size());
	EXPECT_EQ("STATE_TEST_LAND1", x00->getUnownedCoreSubStates()[0]->getHomeStateName());
	EXPECT_EQ("STATE_TEST_LAND2", x00->getUnownedCoreSubStates()[1]->getHomeStateName());
	EXPECT_TRUE(ga9->getUnownedCoreSubStates().empty());
}

TEST(V3World_ClayManagerTests, clayManagerCanInjectVanillaSubStates)
{
	auto [clayManager, polManager] = assignSubStateOwnership();
	const auto& substates = clayManager.getSubStates();

	/*
	link = { eu5 = loc02_land eu5 = loc03_land vic3 = x000003 vic3 = x000004 } #lands->lands // produces substates 1 & 2 for V3's GA2.
	link = { eu5 = loc08_wasteland eu5 = loc09_land vic3 = x000008 vic3 = x000009 } # lake,land->land,lake // produces substate 4, for V3's GA9.
	injected is the vic3 = x000005, x000006 one.
	*/

	ASSERT_EQ(4, substates.size());

	// we're focusing on the 4th substate - injected one.
	const auto& substate4 = substates[3];

	ASSERT_FALSE(substate4->getSourceOwnerTag());
	EXPECT_EQ(2, substate4->getProvinces().size());
	EXPECT_TRUE(substate4->getProvinces().contains("x000005"));
	EXPECT_TRUE(substate4->getProvinces().contains("x000006"));
	EXPECT_EQ("STATE_TEST_LAND3", substate4->getHomeStateName());
	EXPECT_EQ("CCC", substate4->getOwnerTag());
	EXPECT_EQ("CCC", substate4->getOwner()->getTag());
	// linkback to this substate through getOwner() substates vector
	EXPECT_EQ("STATE_TEST_LAND3", substate4->getOwner()->getSubStates()[0]->getHomeStateName());
	// linkback through state's substate ownership vector
	EXPECT_EQ("CCC", substate4->getHomeState()->getSubStates()[0]->getOwnerTag());
}

TEST(V3World_ClayManagerTests, clayManagerCanShoveProvincesIntoSubStates)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	// let's grab a state.
	const auto& state = clayManager.getStates().at("STATE_TEST_LAND3");

	// it has 1 substate.
	ASSERT_EQ(1, state->getSubStates().size());
	// let's grab that substate.
	const auto& substate1 = state->getSubStates()[0];
	EXPECT_EQ(2, substate1->getProvinces().size());
	EXPECT_TRUE(substate1->getProvinces().contains("x000005"));
	EXPECT_TRUE(substate1->getProvinces().contains("x000006"));

	// wipe its provinces.
	substate1->setProvinces({});

	// now shove them.
	clayManager.shoveRemainingProvincesIntoSubStates();

	// now state has have 2 substates.
	ASSERT_EQ(2, state->getSubStates().size());

	// and the second one has provinces shoved into it.
	const auto& substate2 = state->getSubStates()[1];
	EXPECT_EQ(2, substate2->getProvinces().size());
	EXPECT_TRUE(substate2->getProvinces().contains("x000005"));
	EXPECT_TRUE(substate2->getProvinces().contains("x000006"));
}

TEST(V3World_ClayManagerTests, clayManagerCanSquashSubStates)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.squashAllSubStates(polManager);
	std::cout.rdbuf(cout_buffer);

	// we have no squashable states
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] <> Substates squashed, 4 remain, 0 ditched.)"));
	// so let's make one.

	// let's grab some substate.
	const auto& sub = clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates()[0];
	EXPECT_EQ("GA2", sub->getOwnerTag());

	// now refile it.
	EXPECT_EQ(2, polManager.getCountry("GA2")->getSubStates().size());
	polManager.getCountry("GA2")->addSubState(sub);
	EXPECT_EQ(3, polManager.getCountry("GA2")->getSubStates().size());

	EXPECT_EQ(4, clayManager.getSubStates().size());
	clayManager.addSubState(sub);
	EXPECT_EQ(5, clayManager.getSubStates().size());

	EXPECT_EQ(1, clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates().size());
	clayManager.getStates().at("STATE_TEST_LAND1")->addSubState(sub);
	EXPECT_EQ(2, clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates().size());

	// squash again.

	cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.squashAllSubStates(polManager);
	std::cout.rdbuf(cout_buffer);

	// and it's gone.
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] <> Substates squashed, 4 remain, 1 ditched.)"));
	EXPECT_EQ(2, polManager.getCountry("GA2")->getSubStates().size());
	EXPECT_EQ(4, clayManager.getSubStates().size());
	EXPECT_EQ(1, clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates().size());
}

TEST(V3World_ClayManagerTests, provinceOwnershipCanBePinged)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	EXPECT_FALSE(clayManager.getProvinceOwnerTag("x000001"));
	EXPECT_FALSE(clayManager.getProvinceOwnerTag("x000002"));
	EXPECT_EQ("GA2", *clayManager.getProvinceOwnerTag("x000003"));
	EXPECT_EQ("GA2", *clayManager.getProvinceOwnerTag("x000004"));
	EXPECT_EQ("CCC", *clayManager.getProvinceOwnerTag("x000005"));
	EXPECT_EQ("CCC", *clayManager.getProvinceOwnerTag("x000006"));
	EXPECT_FALSE(clayManager.getProvinceOwnerTag("x000007"));
	EXPECT_EQ("GA9", *clayManager.getProvinceOwnerTag("x000008"));
	EXPECT_FALSE(clayManager.getProvinceOwnerTag("x000009"));
	EXPECT_FALSE(clayManager.getProvinceOwnerTag("x000010"));
}

TEST(V3World_ClayManagerTests, unknownLocationsInMappingsAreObjectedAndSkipped)
{
	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	const auto clayManager = generateChunks();

	std::cout.rdbuf(cout_buffer);

	// loc05_unknown is alone in its link, so nothing from the save ever points to it. It is simply never visited.
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("loc05_unknown")));
	// loc06_lake is known to the game but has no save data. Those are lakes and impassables, and we skip them silently.
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("loc06_lake")));
}

TEST(V3World_ClayManagerTests, chunkWeightsComeFromPopulation)
{
	const auto clayManager = generateChunks();
	const auto& chunk = clayManager.getChunks()[1]; // loc02_land (10 people) and loc03_land (1 person) -> x3, x4

	const auto& spData = chunk->getSourceProvinceData();
	ASSERT_EQ(2, spData.size());
	EXPECT_EQ("loc02_land", spData[0].first.name);
	EXPECT_NEAR(10.0 / 11, spData[0].second, 0.0001); // share of link weight
	EXPECT_EQ("loc03_land", spData[1].first.name);
	EXPECT_NEAR(1.0 / 11, spData[1].second, 0.0001);
	EXPECT_DOUBLE_EQ(5.5, chunk->getTotalSourceProvinceWeight()); // averaged.
}

TEST(V3World_ClayManagerTests, locationsSplitAcrossStatesLeaveAShareOfTheirPeopleInEach)
{
	const auto clayManager = distributeChunks();
	const auto& substates = clayManager.getSubStates();

	// loc02_land and loc03_land map to x3 (STATE_TEST_LAND1) and x4 (STATE_TEST_LAND2). Each state got 1 of 2 provinces, so each
	// substate carries half of the people of each location.
	const auto& substate1 = substates[0];
	const auto& substate2 = substates[1];
	ASSERT_EQ("STATE_TEST_LAND1", substate1->getHomeStateName());
	ASSERT_EQ("STATE_TEST_LAND2", substate2->getHomeStateName());

	for (const auto& substate: {substate1, substate2})
	{
		const auto& spData = substate->getSourceProvinceData();
		ASSERT_EQ(2, spData.size());
		ASSERT_EQ(1, spData[0].first.pops.size());
		EXPECT_EQ("culture1", spData[0].first.pops[0].getCulture());
		EXPECT_DOUBLE_EQ(5, spData[0].first.pops[0].getSize());
		ASSERT_EQ(1, spData[1].first.pops.size());
		EXPECT_EQ("culture2", spData[1].first.pops[0].getCulture());
		EXPECT_DOUBLE_EQ(0.5, spData[1].first.pops[0].getSize());
		EXPECT_DOUBLE_EQ(2.75, *substate->getWeight()); // half of averaged 5.5 chunk weight.
	}

	// loc09_land maps to x8 (STATE_TEST_LAND4) and x9 which is a lake in no state. All its people go to LAND4.
	const auto& substate4 = substates[3];
	ASSERT_EQ("STATE_TEST_LAND4", substate4->getHomeStateName());
	const auto& spData = substate4->getSourceProvinceData();
	ASSERT_EQ(2, spData.size()); // loc08_wasteland and loc09_land
	EXPECT_TRUE(spData[0].first.pops.empty());
	ASSERT_EQ(1, spData[1].first.pops.size());
	EXPECT_DOUBLE_EQ(1, spData[1].first.pops[0].getSize());
}

TEST(V3World_ClayManagerTests, substatesOfUnmappedCountriesAreDitched)
{
	auto clayManager = distributeChunks();
	const mappers::CountryMapper countryMapper; // knows nothing.
	const std::map<std::string, std::shared_ptr<V3::Country>> countries;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.assignSubStateOwnership(countries, countryMapper);

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Substate belonging to EU5 TA2 hasn't been mapped over? Ditching.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Substate belonging to EU5 TA9 hasn't been mapped over? Ditching.)"));
	EXPECT_TRUE(clayManager.getSubStates().empty());
}

TEST(V3World_ClayManagerTests, historicalCapitalsCanBePinged)
{
	const auto clayManager = distributeChunks();

	EXPECT_EQ("STATE_TEST_LAND1", clayManager.getHistoricalCapitalState("TA2"));
	EXPECT_EQ("STATE_TEST_LAND1", clayManager.getHistoricalCapitalState("TA3")); // TA3 lost its capital to TA2, but history remembers.
	EXPECT_FALSE(clayManager.getHistoricalCapitalState("TA9"));
}

TEST(V3World_ClayManagerTests, regionQueriesWork)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_EQ("geographic_region_inner_old", clayManager.getParentRegionName("STATE_TEST_1")); // region_a is merged, see below.
	EXPECT_FALSE(clayManager.getParentRegionName("STATE_NONSENSE"));
	ASSERT_TRUE(clayManager.getParentSuperRegion("STATE_TEST_1"));
	EXPECT_EQ("test_1_strategic_regions", clayManager.getParentSuperRegion("STATE_TEST_1")->getName());
	EXPECT_EQ("test_1_strategic_regions", clayManager.getParentSuperRegion("region_a")->getName());
	EXPECT_FALSE(clayManager.getParentSuperRegion("nonsense"));
	EXPECT_THAT(clayManager.getStateNamesForRegion("STATE_TEST_1"), testing::UnorderedElementsAre("STATE_TEST_1"));
	EXPECT_TRUE(clayManager.getStateNamesForRegion("region_a").contains("STATE_TEST_1"));
	EXPECT_TRUE(clayManager.getStateNamesForRegion("test_1_strategic_regions").contains("STATE_TEST_1"));
}

/* Regions in the test installation:
 * test_1_strategic_regions: region_a (TEST_1, TEST_2, LAND1, LAND2), region_b (TEST_3, LAND3), and a commented-out region_inner
 * test_2_strategic_regions: region_c (TEST_4, LAND4, and nonexistent EXCESS)
 * geographic_region_test_continent (test_continent): sr:region_a sr:region_b
 * geographic_region_mixed (mixed): sr:region_c + TEST_1
 * geographic_region_lowlands (low_countries): LAND1, LAND2
 * geographic_region_imposter (region_b): TEST_4
 * geographic_region_broken (broken): sr:region_inner sr:region_nonsense region_c + TEST_3, STATE_NONSENSE
 * geographic_region_inner_old (inner_old): TEST_1, TEST_2
 * geographic_region_lowlands_old (lowlands_old): LAND1, LAND2, LAND3
 * geographic_region_greater_inner_old (greater_inner_old): TEST_1, TEST_2, TEST_3
 * STATE_TEST_LAKE and STATE_TEST_OCEAN1 are in nothing. */

TEST(V3World_ClayManagerTests, geographicRegionsAreLoadedAlongsideSuperRegions)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);

	EXPECT_EQ(2, clayManager.getSuperRegions().size()); // geographic regions are no superregions.
	EXPECT_EQ(9, clayManager.getGeographicRegions().size());
	EXPECT_TRUE(clayManager.getGeographicRegions().contains("geographic_region_test_continent"));
	EXPECT_TRUE(clayManager.getGeographicRegions().contains("geographic_region_inner_old"));
}

TEST(V3World_ClayManagerTests, geographicRegionsResolveStrategicRegionsAndStates)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	const auto& continent = clayManager.getGeographicRegions().at("geographic_region_test_continent");
	EXPECT_EQ(6, continent->getStates().size());
	EXPECT_TRUE(continent->getStates().at("STATE_TEST_1")); // and these are the actual states.
	EXPECT_THAT(clayManager.getStateNamesForRegion("geographic_region_test_continent"),
		 testing::UnorderedElementsAre("STATE_TEST_1", "STATE_TEST_2", "STATE_TEST_LAND1", "STATE_TEST_LAND2", "STATE_TEST_3", "STATE_TEST_LAND3"));

	// region_c's nonexistent STATE_TEST_EXCESS was already dropped, so it doesn't sneak in here either.
	EXPECT_THAT(clayManager.getStateNamesForRegion("geographic_region_mixed"),
		 testing::UnorderedElementsAre("STATE_TEST_4", "STATE_TEST_LAND4", "STATE_TEST_1"));
}

TEST(V3World_ClayManagerTests, brokenGeographicRegionsKeepWhatWorksAndComplain)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.loadStatesIntoSuperRegions();

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(),
		 testing::HasSubstr(
			  R"([WARNING] Geographic region geographic_region_broken references strategic region region_inner which doesn't exist! Skipping it.)"));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr(
			  R"([WARNING] Geographic region geographic_region_broken references strategic region region_nonsense which doesn't exist! Skipping it.)"));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr(R"([WARNING] Attempting to assign state STATE_NONSENSE which doesn't exist to geographic region geographic_region_broken!)"));

	// region_c (without sr:) and STATE_TEST_3 survive.
	EXPECT_THAT(clayManager.getStateNamesForRegion("broken"), testing::UnorderedElementsAre("STATE_TEST_4", "STATE_TEST_LAND4", "STATE_TEST_3"));

	// and the empty one is valid, but empty.
	EXPECT_TRUE(clayManager.regionIsValid("geographic_region_empty"));
	EXPECT_TRUE(clayManager.getStateNamesForRegion("geographic_region_empty").empty());
}

TEST(V3World_ClayManagerTests, regionNamesResolveInOrder)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	// state -> strategic region -> geographic region by key -> by short_key -> legacy alias -> superregion
	EXPECT_EQ("STATE_TEST_1", clayManager.resolveRegionName("STATE_TEST_1"));
	EXPECT_EQ("region_a", clayManager.resolveRegionName("region_a"));
	EXPECT_EQ("geographic_region_mixed", clayManager.resolveRegionName("geographic_region_mixed"));
	EXPECT_EQ("geographic_region_test_continent", clayManager.resolveRegionName("test_continent"));
	EXPECT_EQ("geographic_region_lowlands", clayManager.resolveRegionName("low_countries"));
	EXPECT_EQ("geographic_region_inner_old", clayManager.resolveRegionName("inner_old")); // short_key of an _old one.
	EXPECT_EQ("geographic_region_inner_old", clayManager.resolveRegionName("region_inner"));
	EXPECT_EQ("test_1_strategic_regions", clayManager.resolveRegionName("test_1_strategic_regions"));

	EXPECT_FALSE(clayManager.resolveRegionName("nonsense"));
	EXPECT_FALSE(clayManager.resolveRegionName(""));
	EXPECT_FALSE(clayManager.resolveRegionName("geographic_region_junk"));
	EXPECT_FALSE(clayManager.resolveRegionName("geographic_region_ignored"));
}

TEST(V3World_ClayManagerTests, legacyAliasesPreferOldRegions)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	// region_inner was commented out of strategic regions. Old configurables saying region_inner or inner mean its _old remains.
	EXPECT_EQ("geographic_region_inner_old", clayManager.resolveRegionName("region_inner"));
	EXPECT_EQ("geographic_region_inner_old", clayManager.resolveRegionName("inner"));
	EXPECT_THAT(clayManager.getStateNamesForRegion("region_inner"), testing::UnorderedElementsAre("STATE_TEST_1", "STATE_TEST_2"));

	// lowlands exists both as old and modern. The old one wins, it's what a legacy name meant.
	EXPECT_EQ("geographic_region_lowlands_old", clayManager.resolveRegionName("region_lowlands"));
	EXPECT_EQ("geographic_region_lowlands_old", clayManager.resolveRegionName("lowlands"));

	// No _old? Then the modern geographic region, and failing that the strategic region.
	EXPECT_EQ("geographic_region_mixed", clayManager.resolveRegionName("region_mixed"));
	EXPECT_EQ("geographic_region_test_continent", clayManager.resolveRegionName("region_test_continent"));
	EXPECT_EQ("region_c", clayManager.resolveRegionName("c"));
}

TEST(V3World_ClayManagerTests, overlappingNamesFavorTheMoreSpecificMeaning)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	// geographic_region_imposter has short_key region_b. Strategic region_b goes first.
	EXPECT_EQ("region_b", clayManager.resolveRegionName("region_b"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_3", "region_b"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_4", "region_b"));

	// The imposter is still reachable by its key or by legacy alias.
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_4", "geographic_region_imposter"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_4", "imposter"));

	// And a state sits happily in several overlapping regions at once.
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "region_a"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "test_continent"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "mixed"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "region_inner"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "greater_inner_old"));
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_1", "test_1_strategic_regions"));
}

TEST(V3World_ClayManagerTests, stateIsInRegionCoversEveryResolutionPath)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "STATE_TEST_LAND4"));			// state
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "region_c"));						// strategic region
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "geographic_region_mixed"));	// geographic region
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "mixed"));							// short_key
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "region_mixed"));					// legacy alias
	EXPECT_TRUE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "test_2_strategic_regions")); // superregion

	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "STATE_TEST_4"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "region_a"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "test_continent"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "region_inner"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "test_1_strategic_regions"));

	// Garbage in, false out.
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_LAND4", "nonsense"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_NONSENSE", "region_c"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_NONSENSE", "STATE_NONSENSE"));
	EXPECT_FALSE(clayManager.stateIsInRegion("STATE_TEST_EXCESS", "region_c")); // listed, but doesn't exist.
	EXPECT_FALSE(clayManager.stateIsInRegion("", ""));
}

TEST(V3World_ClayManagerTests, regionValidityCoversEveryResolutionPath)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_TRUE(clayManager.regionIsValid("STATE_TEST_LAKE")); // in no region, but a state nonetheless.
	EXPECT_TRUE(clayManager.regionIsValid("region_b"));
	EXPECT_TRUE(clayManager.regionIsValid("geographic_region_lowlands"));
	EXPECT_TRUE(clayManager.regionIsValid("low_countries"));
	EXPECT_TRUE(clayManager.regionIsValid("region_inner"));
	EXPECT_TRUE(clayManager.regionIsValid("test_2_strategic_regions"));

	EXPECT_FALSE(clayManager.regionIsValid("region_nonsense"));
	EXPECT_FALSE(clayManager.regionIsValid("geographic_region_"));
	EXPECT_FALSE(clayManager.regionIsValid("region_"));
	EXPECT_FALSE(clayManager.regionIsValid("_old"));
}

TEST(V3World_ClayManagerTests, getStateNamesForRegionComplainsAboutNonsense)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	EXPECT_THAT(clayManager.getStateNamesForRegion("low_countries"), testing::UnorderedElementsAre("STATE_TEST_LAND1", "STATE_TEST_LAND2"));
	EXPECT_THAT(clayManager.getStateNamesForRegion("test_2_strategic_regions"), testing::UnorderedElementsAre("STATE_TEST_4", "STATE_TEST_LAND4"));

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	const auto stateNames = clayManager.getStateNamesForRegion("region_atlantis");

	std::cout.rdbuf(cout_buffer);

	EXPECT_TRUE(stateNames.empty());
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Attempting region lookup at region_atlantis failed! It doesn't match anything we know!)"));
}

TEST(V3World_ClayManagerTests, parentRegionPrefersOldRegionsThenStrategicRegions)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	// TEST_1 is in both inner_old and greater_inner_old. The smaller one is more specific.
	EXPECT_EQ("geographic_region_inner_old", clayManager.getParentRegionName("STATE_TEST_1"));
	EXPECT_EQ("geographic_region_greater_inner_old", clayManager.getParentRegionName("STATE_TEST_3"));
	EXPECT_EQ("geographic_region_lowlands_old", clayManager.getParentRegionName("STATE_TEST_LAND1"));

	// Not in any _old region, so the strategic region it's in. Modern overlapping geographic regions (mixed) don't count.
	EXPECT_EQ("region_c", clayManager.getParentRegionName("STATE_TEST_4"));

	// Armies and fleets are headquartered in the live strategic regions, old ones or not.
	EXPECT_EQ("region_a", clayManager.getStrategicRegionName("STATE_TEST_1"));
	EXPECT_EQ("region_c", clayManager.getStrategicRegionName("STATE_TEST_4"));
	EXPECT_FALSE(clayManager.getStrategicRegionName("STATE_NONSENSE"));

	// In nothing at all.
	EXPECT_FALSE(clayManager.getParentRegionName("STATE_TEST_LAKE"));
	EXPECT_FALSE(clayManager.getParentRegionName("STATE_NONSENSE"));
}

TEST(V3World_ClayManagerTests, parentSuperRegionCanBeFoundForAnyRegionName)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	const auto parentName = [&clayManager](const std::string& regionName) -> std::string {
		if (const auto& superRegion = clayManager.getParentSuperRegion(regionName); superRegion)
			return superRegion->getName();
		return "none";
	};

	EXPECT_EQ("test_1_strategic_regions", parentName("STATE_TEST_3"));
	EXPECT_EQ("test_1_strategic_regions", parentName("region_b"));
	EXPECT_EQ("test_1_strategic_regions", parentName("test_continent"));
	EXPECT_EQ("test_1_strategic_regions", parentName("region_inner"));
	EXPECT_EQ("test_2_strategic_regions", parentName("test_2_strategic_regions"));
	EXPECT_EQ("test_2_strategic_regions", parentName("geographic_region_imposter"));

	EXPECT_EQ("none", parentName("mixed"));						 // straddles both superregions.
	EXPECT_EQ("none", parentName("geographic_region_empty")); // holds nothing.
	EXPECT_EQ("none", parentName("STATE_TEST_LAKE"));			 // in no strategic region.
	EXPECT_EQ("none", parentName("nonsense"));
}

TEST(V3World_ClayManagerTests, invalidClaimsCanBeFiltered)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	// GA2 has a claim on STATE_TEST_LAND4 (loc09_land core). X00 (ex-TA3) has claims in LAND1 and LAND2 but owns nothing - dead.
	const auto& land4 = clayManager.getStates().at("STATE_TEST_LAND4")->getSubStates()[0];
	const auto& land1 = clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates()[0];
	EXPECT_THAT(land4->getClaims(), testing::UnorderedElementsAre("GA2"));
	EXPECT_THAT(land1->getClaims(), testing::UnorderedElementsAre("X00"));

	clayManager.filterInvalidClaims(polManager);

	EXPECT_THAT(land4->getClaims(), testing::UnorderedElementsAre("GA2"));
	EXPECT_TRUE(land1->getClaims().empty());
}

TEST(V3World_ClayManagerTests, stateProvinceIDsCanBePinged)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	EXPECT_THAT(clayManager.getStateProvinceIDs("STATE_TEST_LAND3"), testing::UnorderedElementsAre("x000005", "x000006"));
	EXPECT_TRUE(clayManager.getStateProvinceIDs("STATE_NONSENSE").empty());
}

TEST(V3World_ClayManagerTests, resourcesAndLandsharesCanBeRedistributed)
{
	auto [clayManager, polManager] = assignSubStateOwnership();

	clayManager.redistributeResourcesAndLandshares(5);

	// Every land state here has a single substate holding everything.
	EXPECT_DOUBLE_EQ(1.0, clayManager.getStates().at("STATE_TEST_LAND1")->getSubStates()[0]->getLandshare());
	EXPECT_DOUBLE_EQ(1.0, clayManager.getStates().at("STATE_TEST_LAND3")->getSubStates()[0]->getLandshare());
}

TEST(V3World_ClayManagerTests, unknownLocationsSharingALinkAreObjectedAndSkipped)
{
	// atlantis rides along with a real location, but neither the game nor the save know of it. Renamed location, or a removed mod.
	std::stringstream mappingStream;
	mappingStream << "0.0.0 = {\n";
	mappingStream << "\tlink = { eu5 = loc02_land eu5 = atlantis vic3 = x000003 }\n";
	mappingStream << "}\n";
	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings(mappingStream);

	const auto provinceManager = prepLocations();
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	clayManager.generateChunks(provinceMapper, provinceManager);

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Existing provinceMapper mapping for eu5 location atlantis has no match in the save! Skipping.)"));

	// The chunk survives on loc02_land alone.
	ASSERT_EQ(1, clayManager.getChunks().size());
	ASSERT_EQ(1, clayManager.getChunks()[0]->getSourceProvinceData().size());
	EXPECT_EQ("loc02_land", clayManager.getChunks()[0]->getSourceProvinceData()[0].first.name);
}

TEST(V3World_ClayManagerTests, unownedLandIsFilledFromVanillaFirstAndDecentralizedWorldSecond)
{
	// Vanilla gives STATE_TEST_LAND3 to decentralized CCC, and has nothing for STATE_TEST_1..4.
	// Decentralized World offers DWB for LAND3 (vanilla wins), DWA for STATE_TEST_1, TGA (taken by EU5) for STATE_TEST_2, and the
	// real nation TAG for STATE_TEST_3. Only DWA should get in.
	auto clayManager = distributeChunks();
	Mods mods;
	mods.emplace_back("Decentralized World", "TestFiles/configurables/dw_fillorder/");
	const auto dwFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", mods);

	auto countryMapper = std::make_shared<mappers::CountryMapper>();
	std::stringstream rules("link = { eu5 = TA2 vic3 = GA2 } link = { eu5 = TA3 vic3 = TGA } link = { eu5 = TA9 vic3 = GA9 }");
	countryMapper->loadMappingRules(rules);
	V3::PoliticalManager politicalManager;
	politicalManager.initializeVanillaCountries(dwFS, modFS);
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(prepCountries());
	clayManager.assignSubStateOwnership(politicalManager.getCountries(), *countryMapper);

	V3::PopManager popManager;
	popManager.initializeVanillaPops(modFS, 1.0);
	popManager.initializeDWPops(dwFS, 1.0);

	clayManager.injectVanillaSubStates(modFS, dwFS, politicalManager, popManager);

	const auto& land3 = clayManager.getStates().at("STATE_TEST_LAND3");
	ASSERT_EQ(1, land3->getSubStates().size());
	EXPECT_EQ("CCC", land3->getSubStates()[0]->getOwnerTag());
	EXPECT_TRUE(land3->getSubStates()[0]->isVanillaSubState());
	EXPECT_EQ(900, land3->getSubStates()[0]->getSubStatePops().getPopCount()); // vanilla's pops, not DW's

	const auto& test1 = clayManager.getStates().at("STATE_TEST_1");
	ASSERT_EQ(1, test1->getSubStates().size());
	EXPECT_EQ("DWA", test1->getSubStates()[0]->getOwnerTag());
	EXPECT_EQ(2, test1->getSubStates()[0]->getProvinces().size());
	EXPECT_TRUE(test1->hasUnassignedProvinces());										 // x778899, for shoving
	EXPECT_EQ(3000, test1->getSubStates()[0]->getSubStatePops().getPopCount()); // DW's people, all of them: DW listed 2 provinces, we took 2.
	EXPECT_TRUE(test1->getHomelands().contains("dwculture"));

	EXPECT_TRUE(clayManager.getStates().at("STATE_TEST_2")->getSubStates().empty()); // TGA is EU5's now
	EXPECT_TRUE(clayManager.getStates().at("STATE_TEST_3")->getSubStates().empty()); // TAG is a real nation

	EXPECT_EQ("TGA", politicalManager.getCountry("TGA")->getTag());
	EXPECT_TRUE(politicalManager.getCountry("TGA")->getSubStates().empty());
	EXPECT_TRUE(politicalManager.isTagDWOnly("DWA"));
	EXPECT_FALSE(politicalManager.isTagDWOnly("TGA"));
	EXPECT_FALSE(politicalManager.isTagVanillaDecentralized("DWA"));
	EXPECT_TRUE(politicalManager.isTagVanillaDecentralized("CCC"));
}

TEST(V3World_ClayManagerTests, unownedLandIsParkedWithItsPeopleNotDropped)
{
	// loc04_wasteland maps to x000005 and nobody owns it. Its substate doesn't go to anyone, but it isn't forgotten either.
	auto [clayManager, polManager] = assignSubStateOwnership(true);

	ASSERT_EQ(1, clayManager.getUnownedSubStates().size());
	const auto& parked = clayManager.getUnownedSubStates()[0];
	EXPECT_EQ("STATE_TEST_LAND3", parked->getHomeStateName());
	EXPECT_TRUE(parked->getProvinces().contains("x000005"));
	EXPECT_FALSE(parked->getOwner());
	ASSERT_EQ(1, parked->getSourceProvinceData().size());
	EXPECT_EQ("loc04_wasteland", parked->getSourceProvinceData()[0].first.name);
}

TEST(V3World_ClayManagerTests, vanillaOwnersOfUnownedLandRuleTheEU5PeopleLivingThere)
{
	// Vanilla gives STATE_TEST_LAND3 (x000005, x000006) to decentralized CCC, with 900 vanilla people. EU5 has 3k tribesmen in
	// x000005. CCC keeps the land, but its people are now EU5's.
	auto [clayManager, polManager] = assignSubStateOwnership(true);
	const auto& land3 = clayManager.getStates().at("STATE_TEST_LAND3");
	ASSERT_EQ(1, land3->getSubStates().size());
	const auto& ccc = land3->getSubStates()[0];
	EXPECT_EQ(900, ccc->getSubStatePops().getPopCount()); // vanilla's for now.

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	clayManager.transferUnownedPeople();
	std::cout.rdbuf(cout_buffer);

	EXPECT_EQ("CCC", ccc->getOwnerTag());
	EXPECT_TRUE(ccc->isVanillaSubState());
	EXPECT_EQ(0, ccc->getSubStatePops().getPopCount());	// vanilla people step aside, EU5's come in at pop generation.
	EXPECT_EQ(900, ccc->getImportedPops().getPopCount()); // unless EU5's come to nobody.
	ASSERT_EQ(1, ccc->getSourceProvinceData().size());
	const auto& pops = ccc->getSourceProvinceData()[0].first.pops;
	ASSERT_EQ(1, pops.size());
	EXPECT_EQ("culture4", pops[0].getCulture());
	EXPECT_DOUBLE_EQ(3, pops[0].getSize()); // CCC took over all of the parked substate's provinces, so all of its people.
	EXPECT_THAT(log.str(), testing::HasSubstr("[INFO] <> 1 substates on EU5-unowned land took in 3k EU5 people, 0 found nobody there and keep their own."));
}

TEST(V3World_ClayManagerTests, vanillaOwnersOfEmptyUnownedLandKeepTheirOwnPeople)
{
	// Same land, but EU5 has nobody living in loc04_wasteland. Vanilla's people stay.
	auto [clayManager, polManager] = assignSubStateOwnership(false);
	clayManager.transferUnownedPeople();

	const auto& ccc = clayManager.getStates().at("STATE_TEST_LAND3")->getSubStates()[0];
	EXPECT_EQ("CCC", ccc->getOwnerTag());
	EXPECT_EQ(900, ccc->getSubStatePops().getPopCount());
}

TEST(V3World_ClayManagerTests, shovedUnownedLandKeepsItsEU5People)
{
	// Should vanilla and DW have nothing for this land, it gets shoved into a substate for a generated decentralized country. The
	// people living there are still EU5's.
	auto [clayManager, polManager] = assignSubStateOwnership(true);
	const auto& land3 = clayManager.getStates().at("STATE_TEST_LAND3");
	land3->getSubStates()[0]->setProvinces({}); // CCC never came.

	clayManager.shoveRemainingProvincesIntoSubStates();
	clayManager.transferUnownedPeople();

	ASSERT_EQ(2, land3->getSubStates().size());
	const auto& shoved = land3->getSubStates()[1];
	EXPECT_FALSE(shoved->getOwner());
	EXPECT_EQ(2, shoved->getProvinces().size());
	ASSERT_EQ(1, shoved->getSourceProvinceData().size());
	ASSERT_EQ(1, shoved->getSourceProvinceData()[0].first.pops.size());
	EXPECT_DOUBLE_EQ(3, shoved->getSourceProvinceData()[0].first.pops[0].getSize());
}

namespace
{
// Port fixtures: provinces x01-x02 and x03 touch, x05 is an island, x07-x08 another island, x09 sits inland. See port_adjacencies.txt.
std::shared_ptr<V3::SubState> makePortSubState(const std::string& stateName, const std::set<std::string>& provinces, const int population, const bool coastal)
{
	const auto state = std::make_shared<V3::State>();
	state->setStateName(stateName);
	V3::ProvinceMap provinceMap;
	for (const auto& provinceID: provinces)
	{
		const auto province = std::make_shared<V3::Province>();
		province->setName(provinceID);
		if (coastal)
			province->setCoastal();
		provinceMap.emplace(provinceID, province);
	}
	const auto subState = std::make_shared<V3::SubState>(state, provinceMap);
	V3::SubStatePops pops;
	pops.addPop(V3::Pop("swedish", "catholic", "peasants", population));
	subState->setSubStatePops(pops);
	return subState;
}

// A substate of a state the clay manager knows, so it can find its neighbors.
std::shared_ptr<V3::SubState> makeHarborSubState(const std::shared_ptr<V3::State>& state, const std::set<std::string>& provinces, const bool impassable = false)
{
	V3::ProvinceMap provinceMap;
	for (const auto& provinceID: provinces)
	{
		const auto province = std::make_shared<V3::Province>();
		province->setName(provinceID);
		province->setCoastal();
		if (impassable)
			province->setImpassable();
		provinceMap.emplace(provinceID, province);
	}
	const auto subState = std::make_shared<V3::SubState>(state, provinceMap);
	state->addSubState(subState);
	return subState;
}

std::shared_ptr<V3::Country> makePortCountry(const std::string& tag, const std::vector<std::shared_ptr<V3::SubState>>& subStates)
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
} // namespace

TEST(V3World_ClayManagerTests, landmassesAreSubStatesTouchingOverLand)
{
	V3::ClayManager clayManager;
	clayManager.loadAdjacencies("TestFiles/economytest/port_adjacencies.txt");
	const auto capital = makePortSubState("STATE_CAPITAL", {"x01", "x02"}, 1000, true);
	const auto neighbor = makePortSubState("STATE_NEIGHBOR", {"x03"}, 5000, true); // touches the capital over x02-x03.
	const auto island = makePortSubState("STATE_ISLAND", {"x05"}, 1000, true);

	const auto landmasses = clayManager.getLandmasses({capital, island, neighbor});

	ASSERT_EQ(2, landmasses.size());
	EXPECT_THAT(landmasses[0], testing::ElementsAre(capital, neighbor));
	EXPECT_THAT(landmasses[1], testing::ElementsAre(island));
}

TEST(V3World_ClayManagerTests, onePortPerLandmassInItsMostPopulousCoastalSubState)
{
	V3::ClayManager clayManager;
	clayManager.loadAdjacencies("TestFiles/economytest/port_adjacencies.txt");
	const auto capital = makePortSubState("STATE_CAPITAL", {"x01", "x02"}, 1000, true);
	capital->setCapital();
	const auto bigNeighbor = makePortSubState("STATE_NEIGHBOR", {"x03"}, 5000, true); // bigger, but the capital is on the coast too.
	const auto island = makePortSubState("STATE_ISLAND", {"x05"}, 1000, true);
	const auto smallTown = makePortSubState("STATE_SMALL", {"x07"}, 1000, true);
	const auto bigTown = makePortSubState("STATE_BIG", {"x08"}, 3000, true);
	const auto country = makePortCountry("AAA", {capital, bigNeighbor, island, smallTown, bigTown});

	clayManager.designatePortSites({{"AAA", country}});

	EXPECT_TRUE(capital->isPortSite());
	EXPECT_FALSE(bigNeighbor->isPortSite()); // EU4ToVic3 would have built here too.
	EXPECT_TRUE(island->isPortSite());
	EXPECT_FALSE(smallTown->isPortSite());
	EXPECT_TRUE(bigTown->isPortSite());
}

TEST(V3World_ClayManagerTests, coastalCountriesTradeEvenWithoutOverseasHoldings)
{
	V3::ClayManager clayManager;
	clayManager.loadAdjacencies("TestFiles/economytest/port_adjacencies.txt");
	const auto inland = makePortSubState("STATE_CAPITAL", {"x02"}, 9000, false);
	inland->setCapital();
	const auto coast = makePortSubState("STATE_COAST", {"x01"}, 1000, true);
	const auto otherCoast = makePortSubState("STATE_OTHER_COAST", {"x03"}, 2000, true);
	const auto country = makePortCountry("AAA", {inland, coast, otherCoast});

	clayManager.designatePortSites({{"AAA", country}});

	// Capital landlocked, one landmass: the best coastal substate gets the port.
	EXPECT_FALSE(inland->isPortSite());
	EXPECT_FALSE(coast->isPortSite());
	EXPECT_TRUE(otherCoast->isPortSite());
}

TEST(V3World_ClayManagerTests, landlockedAndDecentralizedCountriesGetNoPorts)
{
	V3::ClayManager clayManager;
	clayManager.loadAdjacencies("TestFiles/economytest/port_adjacencies.txt");
	const auto landlocked = makePortSubState("STATE_INLAND", {"x09"}, 9000, false);
	const auto tribal = makePortSubState("STATE_TRIBAL", {"x05"}, 9000, true);
	const auto vanillaImport = makePortSubState("STATE_VANILLA", {"x07"}, 9000, true);
	vanillaImport->setVanillaBuildingElements({"create_building = { building = building_port }"}); // brings its own.
	const auto tribes = makePortCountry("BBB", {tribal});
	V3::ProcessedData data;
	data.type = "decentralized";
	tribes->setProcessedData(data);
	const auto vanillaOwner = makePortCountry("CCC", {vanillaImport});
	const auto noSource = std::make_shared<V3::Country>(); // a vanilla country with no EU5 counterpart
	noSource->setTag("DDD");

	clayManager.designatePortSites({{"AAA", makePortCountry("AAA", {landlocked})}, {"BBB", tribes}, {"CCC", vanillaOwner}, {"DDD", noSource}});

	EXPECT_FALSE(landlocked->isPortSite());
	EXPECT_FALSE(tribal->isPortSite());
	EXPECT_FALSE(vanillaImport->isPortSite());
}

TEST(V3World_ClayManagerTests, coastWithoutHarborsTakesOneFromANeighborWhoKeepsAnother)
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();
	clayManager.loadAdjacencies("TestFiles/economytest/harbor_adjacencies.txt");
	std::stringstream harbors;
	harbors << "nodes={ { province=x000002 type=harbor } { province=x000003 type=harbor } { province=x000004 type=sea } { province=x000011 type=harbor } }";
	clayManager.loadHarbors(harbors);
	const auto& test1 = clayManager.getStates().at("STATE_TEST_1"); // region_a
	const auto& test3 = clayManager.getStates().at("STATE_TEST_3"); // region_b

	const auto ours = makeHarborSubState(test1, {"x000001"});
	const auto theirs = makeHarborSubState(test1, {"x000002", "x000003", "x000004"});
	const auto stranded = makeHarborSubState(test3, {"x000010"});
	const auto lonelyHarbor = makeHarborSubState(test3, {"x000011"}); // the only one they have.
	const auto ice = makeHarborSubState(test3, {"x000012"}, true);		// impassable coast is no coast.
	const auto aaa = makePortCountry("AAA", {ours});
	const auto bbb = makePortCountry("BBB", {theirs});
	const auto ccc = makePortCountry("CCC", {stranded});
	const auto ddd = makePortCountry("DDD", {lonelyHarbor});
	const auto eee = makePortCountry("EEE", {ice});

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	clayManager.shareHarbors({{"AAA", aaa}, {"BBB", bbb}, {"CCC", ccc}, {"DDD", ddd}, {"EEE", eee}});
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(ours->getProvinceIDs(), testing::UnorderedElementsAre("x000001", "x000002")); // x000003 doesn't border us.
	EXPECT_THAT(theirs->getProvinceIDs(), testing::UnorderedElementsAre("x000003", "x000004"));
	EXPECT_THAT(stranded->getProvinceIDs(), testing::UnorderedElementsAre("x000010"));
	EXPECT_THAT(lonelyHarbor->getProvinceIDs(), testing::UnorderedElementsAre("x000011"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     AAA takes harbor x000002 in STATE_TEST_1 from BBB."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[INFO] <> 1 times a country took a harbor from a neighbor, 1 times there was none to take."));
}
