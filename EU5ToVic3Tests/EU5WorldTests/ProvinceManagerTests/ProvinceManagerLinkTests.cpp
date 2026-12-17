#include "BuildingManager/BuildingManager.h"
#include "CountryManager/CountryManager.h"
#include "CultureManager/CultureManager.h"
#include "ProvinceManager/EU5PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "ReligionManager/ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::ProvinceManager prepLocations()
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "stockholm");
	theProvinceManager.registerLocation(2, "norrtalje");
	theProvinceManager.registerLocation(3, "stockholms_skargard");
	theProvinceManager.registerLocation(4, "visby");

	std::stringstream input;
	input << "locations={\n";
	input << "1={ owner=3 controller=4 cores={ 3 4 } culture=1851 religion=12 population={ pops={ 0 1 } } }\n";
	input << "2={ owner=3 cores={ 3 99 } culture=666 religion=999 population={ pops={ 2 3 42 } } }\n"; // broken culture, religion, core and pop.
	input << "3={ market=29 }\n";																								// a sea. No owner, no people.
	input << "4={ owner=77 culture=1851 religion=12 }\n";																// owner doesn't exist.
	input << "}\n";
	theProvinceManager.loadProvinces(input);
	return theProvinceManager;
}

EU5::CultureManager prepCultures()
{
	std::stringstream input;
	input << "database={ 1851={ name=swedish } 1852={ name=danish } 1047={ name=finnish } }\n";
	EU5::CultureManager cultureManager;
	cultureManager.loadCultures(input);
	return cultureManager;
}

EU5::ReligionManager prepReligions()
{
	std::stringstream input;
	input << "database={ 12={ name=catholic } }\n";
	EU5::ReligionManager religionManager;
	religionManager.loadReligions(input);
	return religionManager;
}

EU5::CountryManager prepCountries()
{
	std::stringstream input;
	input << "tags={ 3=SWE 4=DAN }\n";
	input << "database={\n";
	input << "3={ country_name=SWE primary_culture=1851 primary_religion=12 capital=1 }\n";
	input << "4={ country_name=DAN primary_culture=1852 primary_religion=12 }\n";
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	countryManager.linkCultures(prepCultures());
	countryManager.linkReligions(prepReligions());
	return countryManager;
}
} // namespace

TEST(EU5World_ProvinceManagerLinkTests, countriesCanBeLinked)
{
	const auto theProvinceManager = prepLocations();
	const auto countryManager = prepCountries();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theProvinceManager.linkCountries(countryManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& stockholm = theProvinceManager.getSeenLocationByID(1);
	EXPECT_EQ("SWE", stockholm->getOwnerTag());
	EXPECT_EQ("DAN", stockholm->getControllerTag());
	EXPECT_THAT(stockholm->getCores(), testing::UnorderedElementsAre("SWE", "DAN"));
	EXPECT_THAT(theProvinceManager.getSeenLocationByID(2)->getCores(), testing::UnorderedElementsAre("SWE")); // 99 is no one.
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(3)->getOwnerTag().empty());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(4)->getOwnerTag().empty()); // 77 is no one either.
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Country 77 owns 1 locations but doesn't exist. Those are unowned now."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 countries that don't exist own 1 locations. Those are unowned now."));
}

TEST(EU5World_ProvinceManagerLinkTests, culturesAndReligionsCanBeLinked)
{
	const auto theProvinceManager = prepLocations();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theProvinceManager.linkCultures(prepCultures());
	theProvinceManager.linkReligions(prepReligions());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("swedish", theProvinceManager.getSeenLocationByID(1)->getCulture());
	EXPECT_EQ("catholic", theProvinceManager.getSeenLocationByID(1)->getReligion());
	EXPECT_TRUE(theProvinceManager.getSeenLocationByID(2)->getCulture().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Culture 666 is dominant in 1 locations but has no definition."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Religion 999 is dominant in 1 locations but has no definition."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 cultures without a definition are dominant in 1 locations."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 religions without a definition are dominant in 1 locations."));
}

TEST(EU5World_ProvinceManagerLinkTests, popsCanBeLinkedWithFallbacksForBrokenDemographics)
{
	const auto theProvinceManager = prepLocations();
	const auto countryManager = prepCountries();
	theProvinceManager.linkCountries(countryManager);
	theProvinceManager.linkCultures(prepCultures());
	theProvinceManager.linkReligions(prepReligions());

	std::stringstream popInput;
	popInput << "database={\n";
	popInput << "0={ type=nobles culture=1851 religion=12 size=0.2 }\n";
	popInput << "1={ type=peasants culture=1047 religion=12 size=17 }\n";
	popInput << "2={ type=peasants culture=666 religion=999 size=10 }\n"; // broken all around, in a location with broken culture too.
	popInput << "3={ type=burghers culture=1851 religion=12 size=1 }\n";
	popInput << "}\n";
	EU5::PopManager popManager;
	popManager.loadPops(popInput);
	popManager.linkCultures(prepCultures());
	popManager.linkReligions(prepReligions());

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theProvinceManager.linkPops(popManager, countryManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& stockholmPops = theProvinceManager.getSeenLocationByID(1)->getPops();
	ASSERT_EQ(2, stockholmPops.size());
	EXPECT_EQ("swedish", stockholmPops[0].getCulture());
	EXPECT_EQ("finnish", stockholmPops[1].getCulture());
	EXPECT_DOUBLE_EQ(17.2, theProvinceManager.getSeenLocationByID(1)->getPopulation());

	// Norrtalje's own culture is broken too, so the broken pop gets the owner's.
	const auto& norrtaljePops = theProvinceManager.getSeenLocationByID(2)->getPops();
	ASSERT_EQ(2, norrtaljePops.size()); // pop 42 doesn't exist.
	EXPECT_EQ("swedish", norrtaljePops[0].getCulture());
	EXPECT_EQ("catholic", norrtaljePops[0].getReligion());

	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 pops are referenced by locations but don't exist. Ignoring them."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 pops had no usable culture and got their location's or owner's."));
}

TEST(EU5World_ProvinceManagerLinkTests, popsWithNoFallbackGetNoculture)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "nowhere");
	std::stringstream input;
	input << "locations={ 1={ population={ pops={ 0 } } } }\n"; // no owner, no culture, nothing.
	theProvinceManager.loadProvinces(input);

	std::stringstream popInput;
	popInput << "database={ 0={ type=tribesmen culture=666 religion=999 size=1 } }\n";
	EU5::PopManager popManager;
	popManager.loadPops(popInput);

	theProvinceManager.linkPops(popManager, EU5::CountryManager());

	const auto& pops = theProvinceManager.getSeenLocationByID(1)->getPops();
	ASSERT_EQ(1, pops.size());
	EXPECT_EQ("noculture", pops[0].getCulture());
	EXPECT_EQ("noreligion", pops[0].getReligion());
}

TEST(EU5World_ProvinceManagerLinkTests, popsWithoutSizeAreQuietlySkipped)
{
	EU5::ProvinceManager theProvinceManager;
	theProvinceManager.registerLocation(1, "stockholm");
	std::stringstream input;
	input << "locations={ 1={ population={ pops={ 0 1 } } } }\n";
	theProvinceManager.loadProvinces(input);

	std::stringstream popInput;
	popInput << "database={ 0={ type=peasants size=1 } 1={ type=laborers } }\n"; // 1 has no size.
	EU5::PopManager popManager;
	popManager.loadPops(popInput);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theProvinceManager.linkPops(popManager, EU5::CountryManager());
	std::cout.rdbuf(stdOutBuf);

	const auto& pops = theProvinceManager.getSeenLocationByID(1)->getPops();
	ASSERT_EQ(1, pops.size());
	EXPECT_EQ("peasants", pops[0].getType());
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("don't exist")));
}

TEST(EU5World_ProvinceManagerLinkTests, buildingsCanBeLinked)
{
	const auto theProvinceManager = prepLocations();
	std::stringstream input;
	input << "database={\n";
	input << "0={ type=brewery level=1 location=1 owner=3 }\n";
	input << "1={ type=temple level=2 location=1 owner=3 }\n";
	input << "2={ type=marketplace level=1 location=12345 owner=3 }\n"; // nowhere.
	input << "}\n";
	EU5::BuildingManager buildingManager;
	buildingManager.loadBuildings(input);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theProvinceManager.linkBuildings(buildingManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& stockholm = theProvinceManager.getSeenLocationByID(1);
	EXPECT_THAT(stockholm->getBuildingLevels(), testing::UnorderedElementsAre(testing::Pair("brewery", 1), testing::Pair("temple", 2)));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 buildings stand in locations that don't exist. Demolishing them."));
}
