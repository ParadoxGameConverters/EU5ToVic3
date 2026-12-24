#include "AdvanceLoader/AdvanceLoader.h"
#include "CharacterManager/CharacterManager.h"
#include "CoastalMapper/CoastalMapper.h"
#include "ColonialCleanupMapper/ColonialCleanupMapper.h"
#include "CommonFunctions.h"
#include "CountryManager/CountryManager.h"
#include "CountrySetupLoader/CountrySetupLoader.h"
#include "CultureManager/CultureManager.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "NationMergeMapper/NationMergeMapper.h"
#include "ProvinceManager/EU5Location.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"
#include "ReligionManager/ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::CountryManager prepCountries()
{
	std::stringstream input;
	input << "tags={ 0=DUMMY 3=SWE 4=DAN 7=FIN 761=CHI }\n";
	input << "historical_world_population={ 370483.98143 }\n";
	input << "database={\n";
	input << "\t0={ country_name=DUMMY definition=DUMMY country_type=Pirates }\n";
	input << "\t3={ country_name=SWE definition=SWE primary_culture=1851 primary_religion=12 capital=1 government={ ruler=12 heir=13 } }\n";
	input << "\t4={ country_name=DAN definition=DAN primary_culture=1852 primary_religion=12 capital=2 core_locations={ 2 } }\n";
	input << "\t7={ country_name=FIN definition=FIN primary_culture=1047 primary_religion=12 core_locations={ 3 } }\n";
	input << "\t761={ country_name=YUA flag=YUA definition=CHI }\n"; // The Yuan are China, by name of YUA.
	input << "}\n";

	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	return countryManager;
}
} // namespace

TEST(EU5World_CountryManagerTests, defaultManagerIsEmpty)
{
	const EU5::CountryManager countryManager;

	EXPECT_TRUE(countryManager.getCountries().empty());
	EXPECT_EQ(nullptr, countryManager.getCountry(3));
	EXPECT_EQ(nullptr, countryManager.getCountry("SWE"));
}

TEST(EU5World_CountryManagerTests, countriesGetTheirTagsFromTheTagsBlock)
{
	const auto countryManager = prepCountries();

	EXPECT_EQ(5, countryManager.getCountries().size());
	ASSERT_NE(nullptr, countryManager.getCountry(3));
	EXPECT_EQ("SWE", countryManager.getCountry(3)->getTag());
	EXPECT_EQ(countryManager.getCountry(3), countryManager.getCountry("SWE"));
	EXPECT_EQ("CHI", countryManager.getCountry(761)->getTag()); // the tag, not the name.
	EXPECT_EQ("YUA", countryManager.getCountry("CHI")->getNameKey());
	EXPECT_EQ("DUMMY", countryManager.getCountry(0)->getTag()); // 0 is a country like any other.
}

TEST(EU5World_CountryManagerTests, junkTaglessAndDuplicateCountriesAreHandled)
{
	std::stringstream input;
	input << "tags={ 3=SWE 5=SWE }\n"; // 5 is a second Sweden. One is enough.
	input << "database={\n";
	input << "\t3={ country_name=SWE }\n";
	input << "\t4=none\n"; // long gone.
	input << "\t5={ country_name=SWE }\n";
	input << "\t6={ country_name=NOR definition=NOR }\n"; // no tag, but a definition.
	input << "\t8={ country_name=XXX }\n";						// no tag, no definition.
	input << "}\n";

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ(2, countryManager.getCountries().size());
	EXPECT_EQ(3, countryManager.getCountry("SWE")->getID());
	EXPECT_EQ("NOR", countryManager.getCountry(6)->getTag());
	EXPECT_EQ(nullptr, countryManager.getCountry(4));
	EXPECT_EQ(nullptr, countryManager.getCountry(5));
	EXPECT_EQ(nullptr, countryManager.getCountry(8));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country 5 claims tag SWE which belongs to country 3! Dropping it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country 6 has no tag! Using its definition NOR instead."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country 8 has no tag and no definition! Dropping it."));
}

TEST(EU5World_CountryManagerTests, culturesAndReligionsCanBeLinked)
{
	const auto countryManager = prepCountries();
	std::stringstream cultureInput;
	cultureInput << "database={ 1851={ name=swedish } 1852={ name=danish } }\n";
	EU5::CultureManager cultureManager;
	cultureManager.loadCultures(cultureInput);
	std::stringstream religionInput;
	religionInput << "database={ 12={ name=catholic } }\n";
	EU5::ReligionManager religionManager;
	religionManager.loadReligions(religionInput);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkCultures(cultureManager);
	countryManager.linkReligions(religionManager);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("swedish", countryManager.getCountry("SWE")->getPrimaryCulture());
	EXPECT_EQ("catholic", countryManager.getCountry("SWE")->getReligion());
	EXPECT_EQ("danish", countryManager.getCountry("DAN")->getPrimaryCulture());
	EXPECT_TRUE(countryManager.getCountry("FIN")->getPrimaryCulture().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     FIN has primary culture 1047 which has no definition. Leaving it cultureless."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 country cultures (primary, accepted or tolerated) have no definition. Ignored them."));
}

TEST(EU5World_CountryManagerTests, locationsAndCapitalsCanBeLinked)
{
	const auto countryManager = prepCountries();
	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(1, "stockholm");
	provinceManager.registerLocation(2, "roskilde");
	provinceManager.registerLocation(3, "turku");
	std::stringstream input;
	input << "locations={ 1={ owner=3 } 2={ owner=3 } 3={ owner=3 } }\n"; // Sweden took Roskilde, Danish capital.
	provinceManager.loadProvinces(input);
	provinceManager.linkCountries(countryManager);

	countryManager.linkLocations(provinceManager);

	const auto& sweden = countryManager.getCountry("SWE");
	EXPECT_EQ(3, sweden->getLocations().size());
	EXPECT_EQ("stockholm", sweden->getCapital());
	EXPECT_THAT(provinceManager.getSeenLocationByID(1)->getCapitals(), testing::UnorderedElementsAre("SWE"));
	EXPECT_TRUE(countryManager.getCountry("DAN")->getCapital().empty()); // Roskilde is not Danish anymore.
	// But a landless Denmark still remembers Roskilde as home, for its Vic3 definition's sake.
	EXPECT_THAT(provinceManager.getSeenLocationByID(2)->getCapitals(), testing::UnorderedElementsAre("DAN"));
}

TEST(EU5World_CountryManagerTests, charactersCanBeLinked)
{
	const auto countryManager = prepCountries();
	std::stringstream input;
	input << "database={ 12={ country=3 first_name=name_magnus } }\n"; // heir 13 doesn't exist.
	EU5::CharacterManager characterManager;
	characterManager.loadCharacters(input);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkCharacters(characterManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& sweden = countryManager.getCountry("SWE");
	ASSERT_NE(nullptr, sweden->getRuler());
	EXPECT_EQ("name_magnus", sweden->getRuler()->getFirstName());
	EXPECT_EQ(nullptr, sweden->getHeir());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     SWE has heir 13 who doesn't exist! Hunting accident!"));
}

TEST(EU5World_CountryManagerTests, commandersReportToTheirCountry)
{
	const auto countryManager = prepCountries();
	std::stringstream input;
	input << "database={\n";
	input << "\t12={ country=3 first_name=name_magnus roles={ { type=GENERAL start=1330.1.1 } } }\n"; // the ruler leading troops.
	input << "\t20={ country=3 first_name=name_erik roles={ { type=GENERAL start=1330.1.1 } } }\n";
	input << "\t21={ country=3 first_name=name_knut roles={ { type=ADMIRAL start=1330.1.1 end=1335.1.1 } } }\n";	  // retired.
	input << "\t22={ country=3 first_name=name_birger roles={ { type=ADMIRAL start=1330.1.1 } } death_data={ } }\n"; // dead.
	input << "\t23={ country=3 first_name=name_bo roles={ { type=CABINET start=1330.1.1 } } }\n";						  // not a commander.
	input << "\t24={ country=3 first_name=name_olof roles={ { type=EXPLORER start=1330.1.1 } } }\n";
	input << "}\n";
	EU5::CharacterManager characterManager;
	characterManager.loadCharacters(input);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkCharacters(characterManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& sweden = countryManager.getCountry("SWE");
	std::set<std::string> commanders;
	for (const auto& commander: sweden->getCommanders())
		commanders.emplace(commander->getFirstName() + " " + commander->getCommanderRole());
	EXPECT_THAT(commanders, testing::UnorderedElementsAre("name_erik general", "name_olof explorer"));
	EXPECT_THAT(log.str(), testing::HasSubstr("2 generals, admirals and explorers report for duty."));
}

TEST(EU5World_CountryManagerTests, diplomacyCanBeLinked)
{
	const auto countryManager = prepCountries();
	std::stringstream input;
	input << "3={ rivals_2={ list={ { country=4 date=1337.4.1 } } } }\n";
	input << "dependency={ first=3 second=7 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	input << "scripted_mutual={ first=3 second=4 named_targets={ { flag=scripted_relation_type target={ type=relation_type object=alliance } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(input);
	diplomacyManager.linkCountries(countryManager);

	countryManager.linkDiplomacy(diplomacyManager);

	const auto& sweden = countryManager.getCountry("SWE");
	EXPECT_THAT(sweden->getSubjects(), testing::UnorderedElementsAre("FIN"));
	EXPECT_EQ("SWE", countryManager.getCountry("FIN")->getOverlord());
	EXPECT_EQ("vassal", countryManager.getCountry("FIN")->getSubjectType());
	EXPECT_THAT(sweden->getAllies(), testing::UnorderedElementsAre("DAN"));
	EXPECT_THAT(countryManager.getCountry("DAN")->getAllies(), testing::UnorderedElementsAre("SWE"));
	EXPECT_THAT(sweden->getRivals(), testing::UnorderedElementsAre("DAN"));
}

TEST(EU5World_CountryManagerTests, localizationsCanBeInjected)
{
	const auto countryManager = prepCountries();
	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " SWE: \"Sweden\"\n";
	input << " SWE_ADJ: \"Swedish\"\n";
	input << " YUA: \"Yuan\"\n";
	input << " CHI: \"China\"\n";
	EU5::EU5LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(input);

	countryManager.injectLocalizations(localizationLoader);

	EXPECT_EQ("Sweden", countryManager.getCountry("SWE")->getName("english"));
	EXPECT_EQ("Swedish", countryManager.getCountry("SWE")->getAdjective("english"));
	EXPECT_EQ("Yuan", countryManager.getCountry("CHI")->getName("english")); // by country_name, not by tag.
	EXPECT_TRUE(countryManager.getCountry("DAN")->getName("english").empty());
}

TEST(EU5World_CountryManagerTests, namesPointingElsewhereAreFilledIn)
{
	// From an 1828 save and EU5 1.4's loc: a rebel country named after its base, by adjective or by name, and one named "$qom$".
	std::stringstream input;
	input << "tags={ 1=ADA11 2=ADA76 3=ADA77 4=ADA78 }\n";
	input << "database={\n";
	input << "\t1={ country_name={ name=\"CIVILWAR_FACTION_nobles_estate_NAME\" key={ Adjective=\"CIVILWAR_FACTION_nobles_estate_ADJECTIVE\" } "
				"bases={ Base=\"DGH\" } } definition=ADA11 }\n";
	input << "\t2={ country_name={ name=\"CIVILWAR_FACTION_nobles_estate_NAME\" bases={ Base=\"oronckota\" } } definition=ADA76 }\n";
	input << "\t3={ country_name=qom_country definition=ADA77 }\n";
	input << "\t4={ country_name=CIVILWAR_FACTION_NAME definition=ADA78 }\n";
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	std::stringstream locs;
	locs << commonItems::utf8BOM << "l_english:\n";
	locs << " CIVILWAR_FACTION_nobles_estate_NAME: \"$ADJ$ Nobles\"\n";
	locs << " CIVILWAR_FACTION_nobles_estate_ADJECTIVE: \"Noble\"\n";
	locs << " CIVILWAR_FACTION_NAME: \"$ADJ$ Revolt\"\n";
	locs << " DGH: \"Dagestan\"\n";
	locs << " DGH_ADJ: \"Dagestani\"\n";
	locs << " oronckota: \"Oronckota\"\n";
	locs << " qom_country: \"$qom$\"\n";
	locs << " qom: \"Qom\"\n";
	EU5::EU5LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locs);

	countryManager.injectLocalizations(localizationLoader);

	EXPECT_EQ("Dagestani Nobles", countryManager.getCountry("ADA11")->getName("english"));
	EXPECT_EQ("Noble", countryManager.getCountry("ADA11")->getAdjective("english"));
	EXPECT_EQ("Oronckota Nobles", countryManager.getCountry("ADA76")->getName("english")); // a location has no adjective
	EXPECT_EQ("Qom", countryManager.getCountry("ADA77")->getName("english"));
	EXPECT_EQ("Revolt", countryManager.getCountry("ADA78")->getName("english")); // no base, nothing to fill in
}

TEST(EU5World_CountryManagerTests, deadNationsAreDropped)
{
	auto countryManager = prepCountries();
	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(1, "stockholm");
	std::stringstream input;
	input << "locations={ 1={ owner=3 } }\n";
	provinceManager.loadProvinces(input);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	countryManager.filterDeadNations(Configuration::DEADCORES::LeaveAll, provinceManager);

	// Sweden has land, Denmark and Finland have cores, DUMMY and China have nothing.
	EXPECT_EQ(3, countryManager.getCountries().size());
	EXPECT_TRUE(countryManager.getCountry("SWE"));
	EXPECT_TRUE(countryManager.getCountry("DAN"));
	EXPECT_TRUE(countryManager.getCountry("FIN"));
	EXPECT_FALSE(countryManager.getCountry("DUMMY"));
	EXPECT_FALSE(countryManager.getCountry(761));
	EXPECT_THAT(countryManager.getDeadCountries(), testing::UnorderedElementsAre(testing::Key("DUMMY"), testing::Key("CHI"))); // kept aside for names.
}

TEST(EU5World_CountryManagerTests, advancesCanBeLinked)
{
	std::stringstream input;
	input << "tags={ 3=SWE 4=DAN }\n";
	input << "database={\n";
	input << "\t3={ researched_advances={ alphabet=yes pikes=yes brewery=yes muskets=yes lost_mod_advance=yes not_yet=no } }\n";
	input << "\t4={ }\n";
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);

	std::stringstream advances;
	advances << "alphabet = { age = age_1_traditions }\n";
	advances << "pikes = { age = age_1_traditions unlock_unit = pikemen }\n";
	advances << "brewery = { age = age_2_renaissance unlock_building = brewery }\n";
	advances << "muskets = { age = age_3_discovery unlock_unit = musketeers }\n";
	advances << "not_yet = { age = age_6_revolutions }\n";
	std::stringstream categories;
	categories << "military = { unlock_unit }\n";
	categories << "production = { unlock_building }\n";
	mappers::AdvanceCategoryMapper categoryMapper;
	categoryMapper.loadMappingRules(categories);
	EU5::AdvanceLoader advanceLoader;
	advanceLoader.loadAdvances(advances, categoryMapper);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkAdvances(advanceLoader);
	std::cout.rdbuf(stdOutBuf);

	// Every advance weighs as much as its age.
	const auto& sweden = countryManager.getCountry("SWE");
	EXPECT_DOUBLE_EQ(1, sweden->getAdmTech());
	EXPECT_DOUBLE_EQ(2, sweden->getDipTech());
	EXPECT_DOUBLE_EQ(4, sweden->getMilTech()); // 1 + 3
	EXPECT_EQ(3, sweden->getAge());
	EXPECT_EQ(0, countryManager.getCountry("DAN")->getAge());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 researched advances are unknown to the installation (lost_mod_advance and others)."));
}

TEST(EU5World_CountryManagerTests, loansAndBondsAreDebtsOfTheirBorrowers)
{
	std::stringstream countryInput;
	countryInput << "tags={ 3=SWE 4=DAN 5=FUG }\n";
	countryInput << "database={ 3={ } 4={ } 5={ } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);
	countryManager.getCountry("DAN")->addLocation(std::make_shared<EU5::Location>(1, "copenhagen"));

	std::stringstream loanInput;
	loanInput << "database={\n";
	loanInput << "\t822083584=none\n"; // paid off.
	loanInput << "\t603979786={ amount=53.5 interest=0.04865 borrower=3 key=\"government_bond\" bond=yes }\n";
	loanInput << "\t922746893={ amount=100 interest=0.08007 month=55 loan_original_months=60 borrower=3 lender=4 }\n";
	loanInput << "\t922746894={ amount=nan borrower=4 }\n";
	loanInput << "\t922746895={ amount=40 borrower=99 }\n";			 // gone, and its debts with it.
	loanInput << "\t922746896={ amount=70 borrower=3 lender=5 }\n"; // a bank house with no land.
	loanInput << "}\n";
	countryManager.loadLoans(loanInput);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkLoans();
	std::cout.rdbuf(stdOutBuf);

	EXPECT_DOUBLE_EQ(223.5, countryManager.getCountry("SWE")->getDebt()); // owed to a landless bank or not, a debt is a debt.
	EXPECT_DOUBLE_EQ(0, countryManager.getCountry("SWE")->getCredit());
	EXPECT_DOUBLE_EQ(0, countryManager.getCountry("DAN")->getDebt()); // lending is not owing, and garbage is no debt.
	EXPECT_DOUBLE_EQ(100, countryManager.getCountry("DAN")->getCredit());
	EXPECT_DOUBLE_EQ(0, countryManager.getCountry("FUG")->getCredit()); // not on the map, nobody to pay back.
	EXPECT_THAT(log.str(), testing::HasSubstr("<> 1 countries are in debt, 1 debtors have bankrupted."));
	EXPECT_THAT(log.str(), testing::HasSubstr("<> 1 countries are lenders, 1 lenders have bankrupted."));
}

TEST(EU5World_CountryManagerTests, nationsCanBeMerged)
{
	std::stringstream countryInput;
	countryInput << "tags={ 10=BAV 11=NUR 12=ANS 13=WUR 14=AUS 15=JAP 16=KMT 17=SOU 18=ASK }\n";
	countryInput << "database={\n";
	countryInput << "\t10={ country_name=BAV capital=1 }\n";
	countryInput << "\t11={ country_name=NUR capital=3 }\n";
	countryInput << "\t12={ country_name=ANS capital=4 }\n";
	countryInput << "\t13={ country_name=WUR capital=5 }\n";
	countryInput << "\t14={ country_name=AUS capital=6 }\n";
	countryInput << "\t15={ country_name=JAP capital=7 }\n";
	countryInput << "\t16={ country_name=KMT capital=8 }\n";
	countryInput << "\t17={ country_name=SOU capital=9 }\n";
	countryInput << "\t18={ country_name=ASK capital=10 core_locations={ 10 } }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"munchen", "landshut", "nurnberg", "ansbach", "wurzburg", "wien", "kyoto", "kumamoto", "kagoshima", "kamakura"};
	for (auto id = 1; id <= 10; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput;
	locationInput << "locations={ 1={ owner=10 } 2={ owner=10 } 3={ owner=11 } 4={ owner=12 } 5={ owner=13 } 6={ owner=14 }\n";
	locationInput << "\t7={ owner=15 } 8={ owner=16 } 9={ owner=17 } 10={ owner=18 cores={ 18 } } }\n";
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Ansbach is Austria's vassal, so Bavaria keeps its hands off it.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=14 second=12 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	// Ashikaga is shogun, Kumamoto and Satsuma are daimyos.
	std::stringstream organizationInput;
	organizationInput << "database={ 5={ type=japanese_shogunate leader=18 all_members={ 16 17 } countries_with_special_status_v2={ shugo_daimyo={ 17 } } } }\n";
	EU5::InternationalOrganizationManager organizationManager;
	organizationManager.loadOrganizations(organizationInput);
	organizationManager.linkCountries(countryManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { south_german_region = { bavaria_area = { isar_province = { munchen landshut } }\n";
	regionInput << "\tfranconia_area = { main_province = { nurnberg ansbach wurzburg } } } } }\n";
	regionManager.loadRegions(regionInput);

	std::stringstream mergeInput;
	mergeInput << "merge_shogunate = yes shogunate_master = JAP\n";
	mergeInput << "bavaria = { merge = yes master = BAY master = BAV region = bavaria_area region = franconia_area }\n";
	mergeInput << "wurttemberg = { merge = yes master = WUR }\n";			// a master, so not Bavaria's to take in Franconia
	mergeInput << "austria = { merge = no master = AUS slave = WUR }\n"; // off
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge(mergeInput);

	countryManager.mergeNations(nationMergeMapper, provinceManager, regionManager, organizationManager, diplomacyManager);
	countryManager.filterDeadNations(Configuration::DEADCORES::LeaveAll, provinceManager);

	EXPECT_EQ(3, countryManager.getCountry("BAV")->getLocations().size()); // Bavaria, and Nürnberg
	EXPECT_EQ("BAV", provinceManager.getSeenLocationByID(3)->getOwnerTag());
	EXPECT_EQ(1, countryManager.getCountry("ANS")->getLocations().size());
	EXPECT_EQ(1, countryManager.getCountry("WUR")->getLocations().size());
	EXPECT_EQ(4, countryManager.getCountry("JAP")->getLocations().size()); // Japan, shogun and daimyos
	EXPECT_THAT(provinceManager.getSeenLocationByID(10)->getCores(), testing::UnorderedElementsAre("JAP"));
	EXPECT_FALSE(countryManager.getCountry("NUR"));
	EXPECT_FALSE(countryManager.getCountry("KMT"));
	EXPECT_FALSE(countryManager.getCountry("SOU"));
	EXPECT_FALSE(countryManager.getCountry("ASK"));
	EXPECT_EQ("BAV", countryManager.getSurvivor(11)->getTag()); // Nürnberg was eaten, and disposed of as dead since.
	EXPECT_EQ("JAP", countryManager.getSurvivor(16)->getTag());
	EXPECT_EQ("ANS", countryManager.getSurvivor(12)->getTag()); // nobody's meal.
}

TEST(EU5World_CountryManagerTests, aShogunUnitingJapanWithoutJapanBecomesJapan)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=ASK 2=KMT 3=JAP 4=KOR }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=ASK capital=1 core_locations={ 1 } color=rgb { 162 32 65 } }\n";
	countryInput << "\t2={ country_name=KMT capital=2 }\n";
	countryInput << "\t3={ country_name=JAP core_locations={ 2 } }\n"; // long dead
	countryInput << "\t4={ country_name=KOR capital=3 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(1, "kamakura");
	provinceManager.registerLocation(2, "kumamoto");
	provinceManager.registerLocation(3, "hanseong");
	std::stringstream locationInput("locations={ 1={ owner=1 cores={ 1 } } 2={ owner=2 cores={ 3 } } 3={ owner=4 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Korea is the shogun's vassal.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	std::stringstream organizationInput("database={ 5={ type=japanese_shogunate leader=1 all_members={ 2 } } }");
	EU5::InternationalOrganizationManager organizationManager;
	organizationManager.loadOrganizations(organizationInput);
	organizationManager.linkCountries(countryManager);

	std::stringstream mergeInput("merge_shogunate = yes shogunate_master = JAP");
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge(mergeInput);
	countryManager.mergeNations(nationMergeMapper, provinceManager, EU5::RegionManager{}, organizationManager, diplomacyManager);

	EXPECT_FALSE(countryManager.getCountry("ASK"));
	EXPECT_FALSE(countryManager.getCountry(3));				// the old Japan is gone
	EXPECT_EQ(1, countryManager.getSurvivor(3)->getID()); // into the shogun that took its tag,
	EXPECT_EQ(1, countryManager.getSurvivor(2)->getID()); // as did Kumamoto, before any dead were disposed of.
	const auto& japan = countryManager.getCountry("JAP");
	ASSERT_TRUE(japan);
	EXPECT_EQ(1, japan->getID());
	EXPECT_EQ(2, japan->getLocations().size());
	EXPECT_EQ("JAP", japan->getNameKey());
	EXPECT_EQ("JAP", japan->getFlagKey());
	EXPECT_FALSE(japan->getColor()); // Japan's, not Ashikaga's
	EXPECT_THAT(japan->getSubjects(), testing::UnorderedElementsAre("KOR"));
	EXPECT_EQ("JAP", countryManager.getCountry("KOR")->getOverlord());
	EXPECT_EQ("JAP", provinceManager.getSeenLocationByID(1)->getOwnerTag());
	EXPECT_THAT(provinceManager.getSeenLocationByID(1)->getCores(), testing::UnorderedElementsAre("JAP"));
	EXPECT_EQ("JAP", provinceManager.getSeenLocationByID(2)->getOwnerTag());
	EXPECT_THAT(provinceManager.getSeenLocationByID(2)->getCores(), testing::UnorderedElementsAre("JAP"));
	ASSERT_EQ(1, diplomacyManager.getAgreements().size());
	EXPECT_EQ("JAP", diplomacyManager.getAgreements()[0].getFirstTag());
	EXPECT_EQ("KOR", diplomacyManager.getAgreements()[0].getSecondTag());
}

TEST(EU5World_CountryManagerTests, theBiggestIndependentMastersABlockWhoseMastersAreGoneOrSmaller)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=BRA 2=POM 3=MKL 4=SWE }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=BRA capital=1 }\n";
	countryInput << "\t2={ country_name=POM capital=3 }\n";
	countryInput << "\t3={ country_name=MKL capital=4 }\n";
	countryInput << "\t4={ country_name=SWE capital=7 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"berlin", "potsdam", "stettin", "schwerin", "rostock", "wismar", "stockholm"};
	for (auto id = 1; id <= 7; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=1 } 3={ owner=2 } 4={ owner=3 } 5={ owner=3 } 6={ owner=3 } 7={ owner=4 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Mecklenburg is the biggest of them, but it's Sweden's vassal.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=4 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { north_german_region = { brandenburg_area = { mark_province = { berlin potsdam } }\n";
	regionInput << "\tpomerania_area = { pomerania_province = { stettin } } mecklenburg_area = { mecklenburg_province = { schwerin rostock wismar } } }\n";
	regionInput << "\tscandinavian_region = { svealand_area = { uppland_province = { stockholm } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Prussia never was, and Pomerania is smaller than Brandenburg.
	std::stringstream mergeInput(
		 "prussia = { merge = yes master = PRU master = POM region = brandenburg_area region = pomerania_area region = mecklenburg_area }");
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge(mergeInput);

	countryManager.mergeNations(nationMergeMapper, provinceManager, regionManager, EU5::InternationalOrganizationManager{}, diplomacyManager);

	EXPECT_EQ(3, countryManager.getCountry("BRA")->getLocations().size()); // Brandenburg, and Pomerania
	EXPECT_TRUE(countryManager.getCountry("POM")->getLocations().empty());
	EXPECT_EQ(3, countryManager.getCountry("MKL")->getLocations().size());
}

TEST(EU5World_CountryManagerTests, subjectsOfTheEatenAreEatenAsWell)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=BRA 2=POM 3=RUG 4=STO }\n";
	countryInput << "database={ 1={ country_name=BRA capital=1 } 2={ country_name=POM capital=3 }\n";
	countryInput << "\t3={ country_name=RUG capital=4 } 4={ country_name=STO capital=5 } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"berlin", "potsdam", "stettin", "stralsund", "stockholm"};
	for (auto id = 1; id <= 5; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=1 } 3={ owner=2 } 4={ owner=3 } 5={ owner=4 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Both are Pomerania's vassals, one in the block's regions and one outside.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=2 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	diplomacyInput << "dependency={ first=2 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { north_german_region = { brandenburg_area = { mark_province = { berlin potsdam } }\n";
	regionInput << "\tpomerania_area = { pomerania_province = { stettin stralsund } } }\n";
	regionInput << "\tscandinavian_region = { svealand_area = { uppland_province = { stockholm } } } } }\n";
	regionManager.loadRegions(regionInput);

	std::stringstream mergeInput("prussia = { merge = yes master = BRA region = brandenburg_area region = pomerania_area }");
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge(mergeInput);

	countryManager.mergeNations(nationMergeMapper, provinceManager, regionManager, EU5::InternationalOrganizationManager{}, diplomacyManager);

	EXPECT_EQ(4, countryManager.getCountry("BRA")->getLocations().size());
	EXPECT_TRUE(countryManager.getCountry("POM")->getLocations().empty());
	EXPECT_TRUE(countryManager.getCountry("RUG")->getLocations().empty());
	EXPECT_EQ(1, countryManager.getCountry("STO")->getLocations().size());
	EXPECT_EQ("BRA", countryManager.getCountry("STO")->getOverlord());
}

TEST(EU5World_CountryManagerTests, eatenCountriesHandTheirSubjectsOver)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=SWE 2=DAN 3=ICE }\n";
	countryInput << "database={ 1={ country_name=SWE capital=1 } 2={ country_name=DAN capital=2 } 3={ country_name=ICE capital=3 } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	provinceManager.registerLocation(1, "stockholm");
	provinceManager.registerLocation(2, "roskilde");
	provinceManager.registerLocation(3, "reykjavik");
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=3 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=2 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	std::stringstream mergeInput("kalmar = { merge = yes master = SWE slave = DAN }");
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge(mergeInput);
	countryManager.mergeNations(nationMergeMapper, provinceManager, EU5::RegionManager{}, EU5::InternationalOrganizationManager{}, diplomacyManager);

	EXPECT_THAT(countryManager.getCountry("SWE")->getSubjects(), testing::UnorderedElementsAre("ICE"));
	EXPECT_EQ("SWE", countryManager.getCountry("ICE")->getOverlord());
	EXPECT_EQ("vassal", countryManager.getCountry("ICE")->getSubjectType());
	EXPECT_TRUE(countryManager.getCountry("DAN")->getSubjects().empty());
}

TEST(EU5World_CountryManagerTests, colonialPowersHandTheirNewWorldLandToTheirColonies)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=POR 2=BRZ 3=CAS }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=POR capital=1 core_locations={ 3 } }\n";
	countryInput << "\t2={ country_name=BRZ capital=2 }\n";
	countryInput << "\t3={ country_name=CAS capital=9 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"lisboa", "salvador", "bahia", "recife", "natal", "belem", "santos", "havana", "sevilla"};
	for (auto id = 1; id <= 9; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput;
	locationInput << "locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=1 cores={ 1 } } 4={ owner=1 } 5={ owner=1 } 6={ owner=1 }\n";
	locationInput << "\t7={ owner=1 } 8={ owner=1 } 9={ owner=3 } }\n";
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Brazil is Portugal's colony. Portugal has none in the Caribbean.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { iberia_region = { iberia_area = { iberia_province = { lisboa sevilla } } } } }\n";
	regionInput << "america = { south_america = { brazil_region = { brazil_area = { brazil_province = { salvador bahia recife natal belem santos } } } }\n";
	regionInput << "\tnorth_america = { caribbean_region = { cuba_area = { cuba_province = { havana } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Salvador touches Bahia and Santos, Bahia touches Recife, Recife touches Natal and the sea. Belem touches nobody.
	std::stringstream adjacencyInput;
	adjacencyInput << "salvador = { bahia santos } santos = { salvador } bahia = { salvador recife }\n";
	adjacencyInput << "recife = { bahia natal atlantic } natal = { recife } atlantic = { recife }\n";
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = south_america region = north_america");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, false);

	// Everything reaching Salvador through Portuguese land is Brazilian now, cores and all.
	const auto& brazil = countryManager.getCountry("BRZ");
	EXPECT_EQ(5, brazil->getLocations().size()); // salvador, santos, bahia, recife, natal
	EXPECT_EQ("BRZ", provinceManager.getSeenLocationByID(5)->getOwnerTag());
	EXPECT_EQ("BRZ", provinceManager.getSeenLocationByID(7)->getOwnerTag());
	EXPECT_THAT(provinceManager.getSeenLocationByID(3)->getCores(), testing::UnorderedElementsAre("BRZ"));
	EXPECT_THAT(brazil->getCoreLocationIDs(), testing::UnorderedElementsAre(3));

	// Belem touches no colony and Havana has none on its continent. Lisboa is at home.
	const auto& portugal = countryManager.getCountry("POR");
	EXPECT_EQ(3, portugal->getLocations().size()); // lisboa, belem, havana
	EXPECT_EQ("POR", provinceManager.getSeenLocationByID(6)->getOwnerTag());
	EXPECT_EQ("POR", provinceManager.getSeenLocationByID(8)->getOwnerTag());
	EXPECT_TRUE(portugal->getCoreLocationIDs().empty());
	EXPECT_EQ(1, countryManager.getCountry("CAS")->getLocations().size());
}

TEST(EU5World_CountryManagerTests, extremeCleanupLeavesOneColonyPerRegionAndColonizer)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=GBR 2=MAS 3=VIR 4=TEX }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=GBR capital=1 }\n";
	countryInput << "\t2={ country_name=MAS capital=2 }\n";
	countryInput << "\t3={ country_name=VIR capital=3 }\n";
	countryInput << "\t4={ country_name=TEX capital=5 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"london", "boston", "jamestown", "richmond", "austin", "hartford", "philadelphia", "el_paso", "havana"};
	for (auto id = 1; id <= 9; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput;
	locationInput << "locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=3 } 4={ owner=3 } 5={ owner=4 }\n";
	locationInput << "\t6={ owner=1 } 7={ owner=1 } 8={ owner=1 } 9={ owner=1 } }\n";
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Massachusetts, Virginia and Texas are all English colonies.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	diplomacyInput << "dependency={ first=1 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { british_isles_region = { england_area = { england_province = { london } } } } }\n";
	regionInput << "america = { north_america = {\n";
	regionInput << "\teast_coast_region = { east_coast_area = { east_coast_province = { boston jamestown richmond hartford philadelphia } } }\n";
	regionInput << "\taridoamerica_region = { texas_area = { texas_province = { austin el_paso } } }\n";
	regionInput << "\tcaribbean_region = { cuba_area = { cuba_province = { havana } } }\n";
	regionInput << "} }\n";
	regionManager.loadRegions(regionInput);

	// Hartford touches Boston. Philadelphia, El Paso and Havana touch nobody.
	std::stringstream adjacencyInput("boston = { hartford } hartford = { boston }");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = north_america");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, true);

	// Virginia is the bigger of the two east coast colonies, so it takes Massachusetts, Hartford beyond it, and Philadelphia nobody reached.
	EXPECT_TRUE(countryManager.getCountry("MAS")->getLocations().empty());
	EXPECT_EQ(5, countryManager.getCountry("VIR")->getLocations().size()); // jamestown, richmond, boston, hartford, philadelphia
	EXPECT_EQ("VIR", provinceManager.getSeenLocationByID(6)->getOwnerTag());
	EXPECT_EQ("VIR", provinceManager.getSeenLocationByID(7)->getOwnerTag());

	// Texas stays apart and takes El Paso. England has no colony in the Caribbean, so Havana stays English.
	EXPECT_EQ("TEX", provinceManager.getSeenLocationByID(8)->getOwnerTag());
	EXPECT_EQ("GBR", provinceManager.getSeenLocationByID(9)->getOwnerTag());
	EXPECT_THAT(countryManager.getCountry("GBR")->getSubjects(), testing::UnorderedElementsAre("VIR", "TEX"));
}

TEST(EU5World_CountryManagerTests, extremeCleanupFoldsFiefdomsIntoTheColonyOrIntoOneAnother)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=FRA 2=NFR 3=ERI 4=NIA 5=CAY 6=GUA 7=SCO }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=FRA capital=1 }\n";
	countryInput << "\t2={ country_name=NFR capital=2 }\n";
	countryInput << "\t3={ country_name=ERI capital=3 }\n";
	countryInput << "\t4={ country_name=NIA capital=4 }\n";
	countryInput << "\t5={ country_name=CAY capital=6 }\n";
	countryInput << "\t6={ country_name=GUA capital=7 }\n";
	countryInput << "\t7={ country_name=SCO capital=9 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"paris", "montreal", "erie", "niagara", "buffalo", "cayenne", "guadeloupe", "martinique", "edinburgh"};
	for (auto id = 1; id <= 9; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput;
	locationInput << "locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=3 } 4={ owner=4 } 5={ owner=4 }\n";
	locationInput << "\t6={ owner=5 } 7={ owner=6 } 8={ owner=6 } 9={ owner=7 } }\n";
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// New France is a colony. Erie and Niagara are fiefdoms beside it, Cayenne and Guadeloupe fiefdoms in the Caribbean, where France
	// has no colony. Scotland is in a personal union, and at home anyway.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=5 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=6 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	diplomacyInput << "dependency={ first=1 second=7 named_targets={ { flag=subject_type target={ type=subject_type object=personal_union } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { western_europe = { france_region = { france_area = { france_province = { paris edinburgh } } } } }\n";
	regionInput << "america = { north_america = {\n";
	regionInput << "\tcanada_region = { canada_area = { canada_province = { montreal erie niagara buffalo } } }\n";
	regionInput << "\tcaribbean_region = { antilles_area = { antilles_province = { cayenne guadeloupe martinique } } }\n";
	regionInput << "} }\n";
	regionManager.loadRegions(regionInput);

	std::stringstream cleanupInput("region = north_america");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, mappers::CoastalMapper{}, true);

	// New France is the smallest of the three, but it's the colony, so it takes both fiefdoms.
	EXPECT_EQ(4, countryManager.getCountry("NFR")->getLocations().size());
	EXPECT_TRUE(countryManager.getCountry("ERI")->getLocations().empty());
	EXPECT_TRUE(countryManager.getCountry("NIA")->getLocations().empty());

	// No colony in the Caribbean, so the fiefdoms there join the biggest of them.
	EXPECT_EQ(3, countryManager.getCountry("GUA")->getLocations().size());
	EXPECT_TRUE(countryManager.getCountry("CAY")->getLocations().empty());
	EXPECT_EQ("FRA", countryManager.getCountry("GUA")->getOverlord());

	EXPECT_EQ(1, countryManager.getCountry("SCO")->getLocations().size());
	EXPECT_THAT(countryManager.getCountry("FRA")->getSubjects(), testing::UnorderedElementsAre("NFR", "GUA", "SCO"));
}

TEST(EU5World_CountryManagerTests, coloniesNextDoorJoinTheirOverlordWhenAbsorbing)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=RUS 2=SIB 3=YAK 4=KAM 5=ALK }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=RUS capital=1 }\n";
	countryInput << "\t2={ country_name=SIB capital=3 }\n";
	countryInput << "\t3={ country_name=YAK capital=4 }\n";
	countryInput << "\t4={ country_name=KAM capital=5 }\n";
	countryInput << "\t5={ country_name=ALK capital=6 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"moscow", "perm", "tobolsk", "yakutsk", "kamchatka", "sitka"};
	for (auto id = 1; id <= 6; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=1 } 3={ owner=2 } 4={ owner=3 } 5={ owner=4 } 6={ owner=5 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Siberia is a colony, Yakutia and Kamchatka fiefdoms, Alaska a colony overseas.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=5 named_targets={ { flag=subject_type target={ type=subject_type object=colonial_nation } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { eastern_europe = { russian_region = { moscow_area = { moscow_province = { moscow perm } } } } }\n";
	regionInput << "asia = { north_asia = { siberia_region = { siberia_area = { siberia_province = { tobolsk yakutsk kamchatka } } } } }\n";
	regionInput << "america = { north_america = { alaska_region = { alaska_area = { alaska_province = { sitka } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Moscow touches Perm, Perm touches Tobolsk, Tobolsk touches Yakutsk. Kamchatka and Sitka touch nobody.
	std::stringstream adjacencyInput("moscow = { perm } perm = { moscow tobolsk } tobolsk = { perm yakutsk } yakutsk = { tobolsk }");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = north_america region = north_asia");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, false, true);

	// Siberia borders Russia, Yakutia borders Siberia. Both are Russia now.
	EXPECT_EQ(4, countryManager.getCountry("RUS")->getLocations().size());
	EXPECT_EQ("RUS", provinceManager.getSeenLocationByID(3)->getOwnerTag());
	EXPECT_EQ("RUS", provinceManager.getSeenLocationByID(4)->getOwnerTag());
	EXPECT_TRUE(countryManager.getCountry("SIB")->getLocations().empty());
	EXPECT_TRUE(countryManager.getCountry("YAK")->getLocations().empty());

	// Kamchatka and Alaska border nothing of Russia's and stay apart.
	EXPECT_THAT(countryManager.getCountry("RUS")->getSubjects(), testing::UnorderedElementsAre("KAM", "ALK"));
}

TEST(EU5World_CountryManagerTests, ourOwnLandOverlandCarriesAbsorbingOnButAnOutpostDoesNot)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=RUS 2=YAK 3=KAM }\n";
	countryInput << "database={ 1={ country_name=RUS capital=1 } 2={ country_name=YAK capital=4 } 3={ country_name=KAM capital=6 } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"moscow", "perm", "tobolsk", "yakutsk", "okhotsk", "kamchatka"};
	for (auto id = 1; id <= 6; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=1 } 3={ owner=1 } 4={ owner=2 } 5={ owner=1 } 6={ owner=3 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Russia holds Tobolsk and Okhotsk itself, no colony anywhere. Yakutia and Kamchatka are fiefdoms.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { eastern_europe = { russian_region = { moscow_area = { moscow_province = { moscow perm } } } } }\n";
	regionInput << "asia = { north_asia = { siberia_region = { siberia_area = { siberia_province = { tobolsk yakutsk okhotsk kamchatka } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Moscow touches Perm, Perm touches Tobolsk, Tobolsk touches Yakutsk. Okhotsk touches only Kamchatka.
	std::stringstream adjacencyInput(
		 "moscow = { perm } perm = { moscow tobolsk } tobolsk = { perm yakutsk } yakutsk = { tobolsk } okhotsk = { kamchatka } kamchatka = { okhotsk }");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = north_asia");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, false, true);

	// Yakutia borders only Russia's own Tobolsk, which reaches Perm, and joins.
	EXPECT_EQ("RUS", provinceManager.getSeenLocationByID(4)->getOwnerTag());
	EXPECT_TRUE(countryManager.getCountry("YAK")->getLocations().empty());
	// Kamchatka borders only Okhotsk, which reaches nothing of home, and stays apart.
	EXPECT_EQ("KAM", provinceManager.getSeenLocationByID(6)->getOwnerTag());
	EXPECT_EQ(5, countryManager.getCountry("RUS")->getLocations().size());
	EXPECT_THAT(countryManager.getCountry("RUS")->getSubjects(), testing::UnorderedElementsAre("KAM"));
}

TEST(EU5World_CountryManagerTests, onlyLandReachingTheCapitalCarriesAbsorbing)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=RUS 2=SIB 3=KAZ }\n";
	countryInput << "database={ 1={ country_name=RUS capital=1 } 2={ country_name=SIB capital=4 } 3={ country_name=KAZ capital=5 } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"moscow", "perm", "orenburg", "tobolsk", "omsk"};
	for (auto id = 1; id <= 5; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=1 } 3={ owner=1 } 4={ owner=2 } 5={ owner=3 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Siberia and Kazakhia are fiefdoms based in Siberia.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { eastern_europe = { russian_region = { moscow_area = { moscow_province = { moscow perm orenburg } } } } }\n";
	regionInput << "asia = { north_asia = { siberia_region = { siberia_area = { siberia_province = { tobolsk omsk } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Moscow touches Perm, Perm touches Tobolsk. Orenburg, ours but cut off from Moscow, touches only Omsk.
	std::stringstream adjacencyInput("moscow = { perm } perm = { moscow tobolsk } tobolsk = { perm } orenburg = { omsk } omsk = { orenburg }");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = north_asia");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, false, true);

	// Siberia borders Perm, which reaches Moscow, and joins. Kazakhia borders only Orenburg, which doesn't, and stays apart.
	EXPECT_EQ("RUS", provinceManager.getSeenLocationByID(4)->getOwnerTag());
	EXPECT_EQ("KAZ", provinceManager.getSeenLocationByID(5)->getOwnerTag());
	EXPECT_THAT(countryManager.getCountry("RUS")->getSubjects(), testing::UnorderedElementsAre("KAZ"));
}

TEST(EU5World_CountryManagerTests, theWayToTheCapitalLeadsPastOurSubjectsAtHomeWithoutEatingThem)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=RUS 2=URA 3=SIB }\n";
	countryInput << "database={ 1={ country_name=RUS capital=1 } 2={ country_name=URA capital=2 } 3={ country_name=SIB capital=4 } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"moscow", "ufa", "yekaterinburg", "tobolsk"};
	for (auto id = 1; id <= 4; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput("locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=1 } 4={ owner=3 } }");
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// The Urals are a fiefdom at home, Siberia a fiefdom in Siberia.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=1 second=2 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	diplomacyInput << "dependency={ first=1 second=3 named_targets={ { flag=subject_type target={ type=subject_type object=fiefdom } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "europe = { eastern_europe = { russian_region = { moscow_area = { moscow_province = { moscow ufa yekaterinburg } } } } }\n";
	regionInput << "asia = { north_asia = { siberia_region = { siberia_area = { siberia_province = { tobolsk } } } } }\n";
	regionManager.loadRegions(regionInput);

	// Moscow touches Ufa of the Urals, Ufa touches our Yekaterinburg, Yekaterinburg touches Tobolsk.
	std::stringstream adjacencyInput("moscow = { ufa } ufa = { moscow yekaterinburg } yekaterinburg = { ufa tobolsk } tobolsk = { yekaterinburg }");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies(adjacencyInput);

	std::stringstream cleanupInput("region = north_asia");
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup(cleanupInput);

	countryManager.cleanUpColonies(colonialCleanupMapper, regionManager, provinceManager, locationAdjacencies, false, true);

	// Yekaterinburg reaches Moscow past the Urals, so Siberia next to it joins. The Urals stay a fiefdom.
	EXPECT_EQ("RUS", provinceManager.getSeenLocationByID(4)->getOwnerTag());
	EXPECT_EQ("URA", provinceManager.getSeenLocationByID(2)->getOwnerTag());
	EXPECT_THAT(countryManager.getCountry("RUS")->getSubjects(), testing::UnorderedElementsAre("URA"));
}

TEST(EU5World_CountryManagerTests, countriesHoldingLessThanHalfAStateJoinANeighbor)
{
	std::stringstream countryInput;
	countryInput << "tags={ 1=TRI 2=KOL 3=FRA 4=ZWE 5=LOR 6=ODD }\n";
	countryInput << "database={\n";
	countryInput << "\t1={ country_name=TRI capital=1 }\n";
	countryInput << "\t2={ country_name=KOL capital=2 }\n";
	countryInput << "\t3={ country_name=FRA capital=5 }\n";
	countryInput << "\t4={ country_name=ZWE capital=6 }\n";
	countryInput << "\t5={ country_name=LOR capital=7 }\n";
	countryInput << "\t6={ country_name=ODD capital=10 }\n";
	countryInput << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	EU5::ProvinceManager provinceManager;
	const std::vector<std::string> names{"trier", "koln", "bonn", "aachen", "paris", "zweibrucken", "nancy", "metz", "toul", "odd"};
	for (auto id = 1; id <= 10; ++id)
		provinceManager.registerLocation(id, names[id - 1]);
	std::stringstream locationInput;
	locationInput << "locations={ 1={ owner=1 } 2={ owner=2 } 3={ owner=2 } 4={ owner=2 } 5={ owner=3 }\n";
	locationInput << "\t6={ owner=4 } 7={ owner=5 } 8={ owner=5 } 9={ owner=5 } 10={ owner=6 } }\n";
	provinceManager.loadProvinces(locationInput);
	provinceManager.linkCountries(countryManager);
	countryManager.linkLocations(provinceManager);

	// Zweibrücken and Lorraine are French vassals.
	std::stringstream diplomacyInput;
	diplomacyInput << "dependency={ first=3 second=4 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	diplomacyInput << "dependency={ first=3 second=5 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(diplomacyInput);
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	for (const auto& tag: {"TRI", "KOL", "ZWE", "LOR"})
		countryManager.getCountry(tag)->setPrimaryCulture("rhenish");
	countryManager.getCountry("FRA")->setPrimaryCulture("french");
	countryManager.getCountry("ODD")->setPrimaryCulture("oddish");
	for (const auto& tag: {"TRI", "KOL", "FRA", "ZWE", "LOR"})
		countryManager.getCountry(tag)->setReligion("catholic");
	countryManager.getCountry("ODD")->setReligion("odd");

	// The Rhineland has 10 provinces. Trier holds 1, Cologne 3, France 2 there and 2 in the Île-de-France, of 4. Zweibrücken holds 1 and
	// Lorraine 3 of Lorraine's 10. The Odd hold 1 of the Rhineland too, but nobody shares their people or faith.
	const std::map<std::string, std::vector<std::string>> locationStates{{"trier", {"STATE_RHINELAND"}},
		 {"koln", {"STATE_RHINELAND"}},
		 {"bonn", {"STATE_RHINELAND"}},
		 {"aachen", {"STATE_RHINELAND"}},
		 {"paris", {"STATE_RHINELAND", "STATE_RHINELAND", "STATE_ILE_DE_FRANCE", "STATE_ILE_DE_FRANCE"}},
		 {"zweibrucken", {"STATE_LORRAINE"}},
		 {"nancy", {"STATE_LORRAINE"}},
		 {"metz", {"STATE_LORRAINE"}},
		 {"toul", {"STATE_LORRAINE"}},
		 {"odd", {"STATE_RHINELAND"}}};
	const std::map<std::string, int> stateSizes{{"STATE_RHINELAND", 10}, {"STATE_LORRAINE", 10}, {"STATE_ILE_DE_FRANCE", 4}};

	countryManager.mergeStateFragments(locationStates, stateSizes, provinceManager);

	// Trier joins Cologne, its own people, not France next door. Cologne then holds 4 of 10, under half, but has nobody to join.
	EXPECT_EQ("KOL", provinceManager.getSeenLocationByID(1)->getOwnerTag());
	EXPECT_EQ(4, countryManager.getCountry("KOL")->getLocations().size());
	// Zweibrücken, a French vassal, joins Lorraine, another. Lorraine, now 4 of 10, would join France, but France isn't in Lorraine.
	EXPECT_EQ("LOR", provinceManager.getSeenLocationByID(6)->getOwnerTag());
	EXPECT_EQ(4, countryManager.getCountry("LOR")->getLocations().size());
	EXPECT_EQ(1, countryManager.getCountry("ODD")->getLocations().size());
	EXPECT_EQ(1, countryManager.getCountry("FRA")->getLocations().size());
}

TEST(EU5World_CountryManagerTests, landlessNationsAreDroppedByChoice)
{
	// Sweden holds Roskilde, full of Danes, and Turku, full of Swedes. Denmark and Finland have a core there each, and no land.
	auto prepWorld = [](EU5::CountryManager& countryManager, EU5::ProvinceManager& provinceManager) {
		countryManager = prepCountries();
		provinceManager.registerLocation(1, "stockholm");
		provinceManager.registerLocation(2, "roskilde");
		provinceManager.registerLocation(3, "turku");
		std::stringstream input;
		input << "locations={ 1={ owner=3 } 2={ owner=3 } 3={ owner=3 } }\n";
		provinceManager.loadProvinces(input);
		provinceManager.linkCountries(countryManager);
		countryManager.linkLocations(provinceManager);
		countryManager.getCountry("SWE")->setPrimaryCulture("swedish");
		countryManager.getCountry("DAN")->setPrimaryCulture("danish");
		countryManager.getCountry("FIN")->setPrimaryCulture("finnish");
		provinceManager.getSeenLocationByID(2)->setPops({EU5::Pop("peasants", "danish", "catholic", 3.0), EU5::Pop("nobles", "swedish", "catholic", 1.0)});
		provinceManager.getSeenLocationByID(3)->setPops({EU5::Pop("peasants", "swedish", "catholic", 3.0), EU5::Pop("nobles", "finnish", "catholic", 1.0)});
	};

	EU5::CountryManager leaveAll;
	EU5::ProvinceManager leaveAllProvinces;
	prepWorld(leaveAll, leaveAllProvinces);
	leaveAll.filterDeadNations(Configuration::DEADCORES::LeaveAll, leaveAllProvinces);
	EXPECT_TRUE(leaveAll.getCountry("DAN"));
	EXPECT_TRUE(leaveAll.getCountry("FIN"));

	// Danes live on in Roskilde under Swedish rule, so Denmark may rise again. Turku is Swedish, Finland is gone.
	EU5::CountryManager deadCores;
	EU5::ProvinceManager deadCoresProvinces;
	prepWorld(deadCores, deadCoresProvinces);
	deadCores.filterDeadNations(Configuration::DEADCORES::DeadCores, deadCoresProvinces);
	EXPECT_TRUE(deadCores.getCountry("DAN"));
	EXPECT_FALSE(deadCores.getCountry("FIN"));
	EXPECT_FALSE(deadCores.getCountry(7));
	EXPECT_THAT(deadCores.getDeadCountries(), testing::UnorderedElementsAre(testing::Key("DUMMY"), testing::Key("CHI"), testing::Key("FIN")));

	EU5::CountryManager allCores;
	EU5::ProvinceManager allCoresProvinces;
	prepWorld(allCores, allCoresProvinces);
	allCores.filterDeadNations(Configuration::DEADCORES::AllCores, allCoresProvinces);
	EXPECT_FALSE(allCores.getCountry("DAN"));
	EXPECT_FALSE(allCores.getCountry("FIN"));
	EXPECT_TRUE(allCores.getCountry("SWE"));
	EXPECT_THAT(allCores.getDeadCountries(),
		 testing::UnorderedElementsAre(testing::Key("DUMMY"), testing::Key("CHI"), testing::Key("DAN"), testing::Key("FIN")));
}

TEST(EU5World_CountryManagerTests, countriesRepaintedInEU5AreFlagged)
{
	std::stringstream input;
	input << "tags={ 1=SWE 2=DAN 3=GBR 4=C01 }\n";
	input << "database={\n";
	input << "\t1={ country_name=SWE definition=SWE color=rgb { 10 20 30 } }\n";			  // as set up.
	input << "\t2={ country_name=DAN definition=DAN color=rgb { 200 0 0 } }\n";			  // the player picked this one.
	input << "\t3={ country_name=GBR flag=GBR definition=ENG color=rgb { 41 51 61 } }\n"; // England's color, within rounding.
	input << "\t4={ country_name=C01 definition=C01 color=rgb { 1 2 3 } }\n";				  // a colony nobody set up.
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);

	std::stringstream setups;
	setups << "SWE = { color = rgb { 10 20 30 } }\n";
	setups << "DAN = { color = rgb { 100 0 0 } }\n";
	setups << "ENG = { color = rgb { 40 50 60 } }\n";
	EU5::CountrySetupLoader countrySetupLoader;
	countrySetupLoader.loadCountrySetups(setups, commonItems::Color::Factory());

	countryManager.flagCustomColors(countrySetupLoader);

	EXPECT_FALSE(countryManager.getCountry("SWE")->hasCustomColor());
	EXPECT_TRUE(countryManager.getCountry("DAN")->hasCustomColor());
	EXPECT_FALSE(countryManager.getCountry("GBR")->hasCustomColor());
	EXPECT_FALSE(countryManager.getCountry("C01")->hasCustomColor());
}

TEST(EU5World_CountryManagerTests, countriesGoingByAnotherCountrysNameAreFlagged)
{
	std::stringstream input;
	input << "tags={ 1=CHI 2=SWE 3=ABA11 4=DAN }\n";
	input << "database={\n";
	input << "\t1={ country_name=YUA definition=CHI }\n";		 // the Yuan rule China.
	input << "\t2={ country_name=SWE definition=SWE }\n";		 // Sweden is Sweden.
	input << "\t3={ country_name=daule definition=ABA11 }\n"; // a colony named after where it sits.
	input << "\t4={ country_name=GBR definition=DAN }\n";		 // Denmark formed Great Britain, somehow.
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	std::stringstream locs;
	locs << commonItems::utf8BOM << "l_english:\n";
	locs << " YUA: \"Yuan\"\n";
	locs << " SWE: \"Sweden\"\n";
	locs << " daule: \"Daule\"\n";
	locs << " GBR: \"Great Britain\"\n";
	EU5::EU5LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locs);
	countryManager.injectLocalizations(localizationLoader);

	std::stringstream setups("YUA = { color = rgb { 1 1 1 } } SWE = { color = rgb { 2 2 2 } }");
	std::stringstream formables("GBR_f = { tag = GBR color = rgb { 3 3 3 } }");
	EU5::CountrySetupLoader countrySetupLoader;
	countrySetupLoader.loadCountrySetups(setups, commonItems::Color::Factory());
	countrySetupLoader.loadFormables(formables, commonItems::Color::Factory());

	countryManager.flagCustomNames(countrySetupLoader);

	EXPECT_TRUE(countryManager.getCountry("CHI")->hasCustomName());
	EXPECT_FALSE(countryManager.getCountry("SWE")->hasCustomName());
	EXPECT_FALSE(countryManager.getCountry("ABA11")->hasCustomName());
	EXPECT_TRUE(countryManager.getCountry("DAN")->hasCustomName());
}

TEST(EU5World_CountryManagerTests, coloniesThePlayerRenamedGoByTheirNewNamesAndAreFlagged)
{
	std::stringstream input;
	input << "tags={ 1=ABA11 2=ABA12 }\n";
	input << "database={\n";
	input << "\t1={ country_name={ name=\"daule\" key={ Custom_Name=\"Nueva Dalmacia\" } } definition=ABA11 }\n"; // renamed by the player.
	input << "\t2={ country_name=nomlaki definition=ABA12 }\n";																	  // as EU5 named it.
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	std::stringstream locs;
	locs << commonItems::utf8BOM << "l_english:\n";
	locs << " daule: \"Daule\"\n";
	locs << " nomlaki: \"Nomlaki\"\n";
	EU5::EU5LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locs);
	countryManager.injectLocalizations(localizationLoader);

	countryManager.flagCustomNames(EU5::CountrySetupLoader());

	EXPECT_EQ("Nueva Dalmacia", countryManager.getCountry("ABA11")->getName("english"));
	EXPECT_TRUE(countryManager.getCountry("ABA11")->hasCustomName());
	EXPECT_EQ("Nomlaki", countryManager.getCountry("ABA12")->getName("english"));
	EXPECT_FALSE(countryManager.getCountry("ABA12")->hasCustomName());
}
