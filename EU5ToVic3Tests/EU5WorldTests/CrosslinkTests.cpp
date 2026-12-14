#include "BuildingManager/BuildingManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CharacterManager/DynastyManager.h"
#include "CountryManager/CountryManager.h"
#include "CultureManager/CultureManager.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "ProvinceManager/EU5PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ReligionManager/ReligionManager.h"
#include "WarManager/WarManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

/* These follow EU5::World::crosslinkDatabases() step by step over a tiny, anonymised slice of a 1337 save: Sweden holding Stockholm
 * and Finland as a vassal, Denmark as an ally, a pop or two, and a sprinkle of garbage the way modded saves like it. */

namespace
{
struct MiniWorld
{
	EU5::ProvinceManager provinceManager;
	EU5::CountryManager countryManager;
	EU5::PopManager popManager;
	EU5::BuildingManager buildingManager;
	EU5::CultureManager cultureManager;
	EU5::ReligionManager religionManager;
	EU5::CharacterManager characterManager;
	EU5::DynastyManager dynastyManager;
	EU5::DiplomacyManager diplomacyManager;
	EU5::WarManager warManager;
};

MiniWorld loadMiniWorld()
{
	MiniWorld world;

	// metadata compatibility.locations = { stockholm norrtalje turku stockholms_skargard }
	world.provinceManager.registerLocation(1, "stockholm");
	world.provinceManager.registerLocation(2, "norrtalje");
	world.provinceManager.registerLocation(3, "turku");
	world.provinceManager.registerLocation(4, "stockholms_skargard");

	std::stringstream cultures;
	cultures << "database={\n";
	cultures << "\t1047={ name=finnish culture_definition=finnish language=finnic_language }\n";
	cultures << "\t1851={ name=swedish culture_definition=swedish language=swedish_dialect }\n";
	cultures << "\t1852={ name=danish culture_definition=danish language=danish_dialect }\n";
	cultures << "}\n";
	world.cultureManager.loadCultures(cultures);

	std::stringstream religions;
	religions << "database={ 12={ name=catholic key=catholic definition=catholic group=christian } }\n";
	world.religionManager.loadReligions(religions);

	std::stringstream dynasties;
	dynasties << "database={ 1={ key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty } }\n";
	world.dynastyManager.loadDynasties(dynasties);

	std::stringstream characters;
	characters << "database={\n";
	characters << "\t12={ country=3 first_name=name_magnus culture=1851 religion=12 dynasty=1 adm=16 dip=5 mil=26 }\n";
	characters << "\t13={ country=3 first_name=name_eric culture=1851 religion=12 dynasty=1 }\n";
	characters << "}\n";
	world.characterManager.loadCharacters(characters);

	std::stringstream countries;
	countries << "tags={ 0=DUMMY 3=SWE 4=DAN 7=FIN }\n";
	countries << "database={\n";
	countries << "\t0={ country_name=DUMMY country_type=Pirates }\n";
	countries << "\t3={ country_name=SWE primary_culture=1851 accepted_cultures={ 1047 } primary_religion=12 capital=1 "
					 "government={ type=monarchy ruler=12 heir=13 } }\n";
	countries << "\t4={ country_name=DAN primary_culture=1852 primary_religion=12 core_locations={ 2 } }\n";
	countries << "\t7={ country_name=FIN primary_culture=1047 primary_religion=12 capital=3 }\n";
	countries << "}\n";
	world.countryManager.loadCountries(countries);

	std::stringstream buildings;
	buildings << "database={ 0={ type=brewery level=1 location=1 owner=3 } 1={ type=temple level=1 location=3 owner=7 } }\n";
	world.buildingManager.loadBuildings(buildings);

	std::stringstream pops;
	pops << "database={\n";
	pops << "\t0={ type=nobles estate=nobles_estate culture=1851 status=Primary religion=12 size=0.21861 }\n";
	pops << "\t5={ type=peasants estate=peasants_estate culture=1851 status=Primary religion=12 size=17.13552 }\n";
	pops << "\t6={ type=peasants estate=peasants_estate culture=1001 religion=12 size=0.691 }\n"; // culture 1001 isn't in this save.
	pops << "\t7={ type=peasants estate=peasants_estate culture=1047 religion=12 size=11.5 }\n";
	pops << "\t8=none\n";
	pops << "}\n";
	world.popManager.loadPops(pops);

	std::stringstream diplomacy;
	diplomacy << "3={ rivals_2={ list={ { country=4 date=1337.4.1 } } } }\n";
	diplomacy << "dependency={ first=3 second=7 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	diplomacy << "scripted_mutual={ first=3 second=4 named_targets={ { flag=scripted_relation_type target={ type=relation_type object=alliance } } } }\n";
	world.diplomacyManager.loadDiplomacy(diplomacy);

	std::stringstream wars;
	wars << "database={ 0={ all={ { country=3 all_history={ { request={ side=Attacker } } } status=Active } { country=4 all_history={ { request={ "
			  "side=Defender } } } status=Active } } original_attacker=3 original_attacker_target=4 war_name=BROTHERS_WAR } }\n";
	world.warManager.loadWars(wars);

	std::stringstream locations;
	locations << "locations={\n";
	locations << "\t1={ owner=3 controller=3 cores={ 3 } culture=1851 religion=12 rank=town development=20.75 population={ pops={ 0 5 6 } } }\n";
	locations << "\t2={ owner=3 controller=3 cores={ 3 4 } culture=1851 religion=12 population={ pops={ 8 } } }\n"; // pop 8 is dead.
	locations << "\t3={ owner=7 controller=7 cores={ 7 } culture=1047 religion=12 population={ pops={ 7 } } }\n";
	locations << "\t4={ market=29 }\n";
	locations << "}\n";
	world.provinceManager.loadProvinces(locations);

	return world;
}

MiniWorld crosslinkMiniWorld()
{
	auto world = loadMiniWorld();
	world.countryManager.linkCultures(world.cultureManager);
	world.countryManager.linkReligions(world.religionManager);
	world.provinceManager.linkCountries(world.countryManager);
	world.countryManager.linkLocations(world.provinceManager);
	world.provinceManager.linkCultures(world.cultureManager);
	world.provinceManager.linkReligions(world.religionManager);
	world.popManager.linkCultures(world.cultureManager);
	world.popManager.linkReligions(world.religionManager);
	world.provinceManager.linkPops(world.popManager, world.countryManager);
	world.provinceManager.linkBuildings(world.buildingManager);
	world.characterManager.linkCultures(world.cultureManager);
	world.characterManager.linkReligions(world.religionManager);
	world.characterManager.linkDynasties(world.dynastyManager);
	world.countryManager.linkCharacters(world.characterManager);
	world.diplomacyManager.linkCountries(world.countryManager);
	world.countryManager.linkDiplomacy(world.diplomacyManager);
	world.warManager.linkCountries(world.countryManager);
	world.countryManager.filterDeadNations(Configuration::DEADCORES::LeaveAll, world.provinceManager);
	return world;
}
} // namespace

TEST(EU5World_CrosslinkTests, locationsLearnTheirOwnersCoresAndCapitals)
{
	const auto world = crosslinkMiniWorld();

	const auto& stockholm = world.provinceManager.getSeenLocationByID(1);
	EXPECT_EQ("SWE", stockholm->getOwnerTag());
	EXPECT_EQ("SWE", stockholm->getControllerTag());
	EXPECT_THAT(stockholm->getCores(), testing::UnorderedElementsAre("SWE"));
	EXPECT_THAT(stockholm->getCapitals(), testing::UnorderedElementsAre("SWE"));
	EXPECT_THAT(world.provinceManager.getSeenLocationByID(2)->getCores(), testing::UnorderedElementsAre("SWE", "DAN"));
	EXPECT_THAT(world.provinceManager.getSeenLocationByID(3)->getCapitals(), testing::UnorderedElementsAre("FIN"));
	EXPECT_TRUE(world.provinceManager.getSeenLocationByID(4)->getOwnerTag().empty());
}

TEST(EU5World_CrosslinkTests, locationsGetTheirPopsWithNamedDemographics)
{
	const auto world = crosslinkMiniWorld();

	const auto& stockholmPops = world.provinceManager.getSeenLocationByID(1)->getPops();
	ASSERT_EQ(3, stockholmPops.size());
	EXPECT_EQ("nobles", stockholmPops[0].getType());
	EXPECT_EQ("swedish", stockholmPops[0].getCulture());
	EXPECT_EQ("catholic", stockholmPops[0].getReligion());
	EXPECT_EQ("swedish", stockholmPops[2].getCulture()); // 1001 doesn't exist, so the pop takes Stockholm's culture.
	EXPECT_NEAR(18.04513, world.provinceManager.getSeenLocationByID(1)->getPopulation(), 0.00001);

	EXPECT_TRUE(world.provinceManager.getSeenLocationByID(2)->getPops().empty()); // Its only pop is dead.
	EXPECT_EQ("finnish", world.provinceManager.getSeenLocationByID(3)->getPops()[0].getCulture());
	EXPECT_THAT(world.provinceManager.getSeenLocationByID(1)->getBuildingLevels(), testing::UnorderedElementsAre(testing::Pair("brewery", 1)));
}

TEST(EU5World_CrosslinkTests, countriesGetEverythingTheyNeed)
{
	const auto world = crosslinkMiniWorld();

	const auto& sweden = world.countryManager.getCountry("SWE");
	ASSERT_NE(nullptr, sweden);
	EXPECT_EQ("swedish", sweden->getPrimaryCulture());
	EXPECT_THAT(sweden->getAcceptedCultures(), testing::UnorderedElementsAre("finnish"));
	EXPECT_EQ("catholic", sweden->getReligion());
	EXPECT_EQ("stockholm", sweden->getCapital());
	EXPECT_EQ(2, sweden->getLocations().size());
	ASSERT_NE(nullptr, sweden->getRuler());
	EXPECT_EQ("name_magnus", sweden->getRuler()->getFirstName());
	EXPECT_EQ("bjalbo_atten_dynasty", sweden->getRuler()->getDynastyName());
	EXPECT_EQ("swedish", sweden->getRuler()->getCulture());
	EXPECT_EQ("name_eric", sweden->getHeir()->getFirstName());
	EXPECT_THAT(sweden->getSubjects(), testing::UnorderedElementsAre("FIN"));
	EXPECT_THAT(sweden->getAllies(), testing::UnorderedElementsAre("DAN"));
	EXPECT_THAT(sweden->getRivals(), testing::UnorderedElementsAre("DAN"));

	const auto& finland = world.countryManager.getCountry("FIN");
	EXPECT_EQ("SWE", finland->getOverlord());
	EXPECT_EQ("vassal", finland->getSubjectType());
}

TEST(EU5World_CrosslinkTests, deadNationsAreGoneButCoreHoldersStay)
{
	const auto world = crosslinkMiniWorld();

	EXPECT_EQ(3, world.countryManager.getCountries().size());
	EXPECT_FALSE(world.countryManager.getCountry("DUMMY"));
	EXPECT_TRUE(world.countryManager.getCountry("DAN")); // landless, but has a core on Norrtalje.
}

TEST(EU5World_CrosslinkTests, warsKnowTheirSides)
{
	const auto world = crosslinkMiniWorld();

	ASSERT_EQ(1, world.warManager.getWars().size());
	const auto& war = world.warManager.getWars().at(0);
	EXPECT_EQ("BROTHERS_WAR", war->getName());
	EXPECT_THAT(war->getAttackers(), testing::ElementsAre("SWE"));
	EXPECT_THAT(war->getDefenders(), testing::ElementsAre("DAN"));
}
