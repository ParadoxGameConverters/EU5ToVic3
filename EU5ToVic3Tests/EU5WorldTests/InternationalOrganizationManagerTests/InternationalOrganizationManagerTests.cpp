#include "CharacterManager/CharacterManager.h"
#include "CountryManager/CountryManager.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::InternationalOrganizationManager prepOrganizations()
{
	std::stringstream input;
	input << "database={\n";
	// The HRE: emperor 2161 (BOH), electors, a free city, a member that no longer exists (99).
	input << "\t0={ type=hre map_color=rgb { 178 148 89 } creation_date=962.2.2 all_members={ 2161 2156 2191 99 } leader=2161\n";
	input << "\t\timplemented_laws={ golden_bull={ date=1333.4.1 days=730 object=no_golden_bull_policy }\n";
	input << "\t\t\timperial_voting_law={ date=1333.4.1 object=free_electorate_policy } }\n";
	input << "\t\tcountries_with_special_status_v2={ emperor={ 2161 } elector={ 2156 } archbishop_elector={ } free_city={ 2191 99 } } }\n";
	// Sweden and Norway share Magnus Eriksson, a Swede. No leader= for unions.
	input << "\t53={ type=union last_leader_change=1337.4.1 creation_date=1337.4.1 all_members={ 6 3 }\n";
	input << "\t\tcountries_with_special_status_v2={ senior_partner={ } junior_partner={ } } }\n";
	// A union whose shared ruler isn't anybody's own. The bigger member leads.
	input << "\t54={ type=union creation_date=1300.1.1 all_members={ 4 7 } }\n";
	input << "\t58={ type=marriage_union creation_date=1337.4.1 all_members={ 1143 1568 1142 } }\n";
	input << "\t60={ type=middle_kingdom leader=761 all_members={ 761 } }\n";
	input << "\t61={ all_members={ 3 } }\n"; // no type, no use.
	input << "\t62=none\n";						  // disbanded long ago.
	input << "}\n";

	EU5::InternationalOrganizationManager organizationManager;
	organizationManager.loadOrganizations(input);
	return organizationManager;
}

EU5::CountryManager prepCountries()
{
	std::stringstream input;
	input << "tags={ 3=SWE 4=DAN 6=NOR 7=FIN 761=CHI 1142=ARA 1143=CAS 1568=LEO 2156=SAX 2161=BOH 2191=LUB }\n";
	input << "database={\n";
	input << "\t3={ country_name=SWE government={ ruler=12 } }\n";
	input << "\t6={ country_name=NOR government={ ruler=12 } }\n";
	input << "\t4={ country_name=DAN government={ ruler=20 } owned_locations={ 1 2 3 } }\n";
	input << "\t7={ country_name=FIN government={ ruler=20 } owned_locations={ 4 } }\n";
	input << "\t761={ country_name=YUA }\n";
	input << "\t1142={ country_name=ARA } 1143={ country_name=CAS } 1568={ country_name=LEO }\n";
	input << "\t2156={ country_name=SAX } 2161={ country_name=BOH } 2191={ country_name=LUB }\n";
	input << "}\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);

	std::stringstream characters;
	characters << "database={ 12={ country=3 first_name=name_magnus } 20={ country=999 first_name=name_regent } }\n";
	EU5::CharacterManager characterManager;
	characterManager.loadCharacters(characters);
	countryManager.linkCharacters(characterManager);
	return countryManager;
}
} // namespace

TEST(EU5World_InternationalOrganizationTests, primitivesCanBeLoaded)
{
	std::stringstream input;
	input << "type=hre creation_date=962.2.2 all_members={ 2161 2156 } leader=2161\n";
	input << "implemented_laws={ imperial_voting_law={ date=1333.4.1 days=730 object=erbkaisertum_policy } broken_law=7 }\n";
	input << "countries_with_special_status_v2={ emperor={ 2161 } elector={ 2156 } primas_germaniae={ } }\n";
	const EU5::InternationalOrganization organization(input, 0);

	EXPECT_EQ(0, organization.getID());
	EXPECT_EQ("hre", organization.getType());
	EXPECT_EQ(2161, organization.getLeaderID());
	EXPECT_THAT(organization.getMemberIDs(), testing::ElementsAre(2161, 2156));
	EXPECT_EQ(date("962.2.2"), organization.getCreationDate());
	EXPECT_THAT(organization.getSpecialStatusIDs().at("elector"), testing::ElementsAre(2156));
	EXPECT_TRUE(organization.getSpecialStatusIDs().at("primas_germaniae").empty());
	EXPECT_TRUE(organization.hasPolicy("erbkaisertum_policy"));
	EXPECT_FALSE(organization.hasPolicy("free_electorate_policy"));
	EXPECT_FALSE(organization.getLaws().contains("broken_law"));
}

TEST(EU5World_InternationalOrganizationManagerTests, organizationsCanBeLoadedAndGarbageIgnored)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto organizationManager = prepOrganizations();
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ(5, organizationManager.getOrganizations().size()); // untyped 61 and disbanded 62 are gone.
	ASSERT_TRUE(organizationManager.getOrganization("hre"));
	EXPECT_EQ(0, organizationManager.getOrganization("hre")->getID());
	EXPECT_EQ(2, organizationManager.getOrganizations("union").size());
	EXPECT_FALSE(organizationManager.getOrganization("catholic_church"));
	EXPECT_TRUE(organizationManager.getOrganizations("catholic_church").empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] International organization 61 has no type. Ignoring it."));
}

TEST(EU5World_InternationalOrganizationManagerTests, countriesCanBeLinked)
{
	auto organizationManager = prepOrganizations();
	organizationManager.linkCountries(prepCountries());

	const auto& hre = organizationManager.getOrganization("hre");
	EXPECT_EQ("BOH", hre->getLeader());
	EXPECT_THAT(hre->getMembers(), testing::UnorderedElementsAre("BOH", "SAX", "LUB")); // 99 is no more.
	EXPECT_THAT(hre->getCountriesWithStatus("elector"), testing::UnorderedElementsAre("SAX"));
	EXPECT_THAT(hre->getCountriesWithStatus("free_city"), testing::UnorderedElementsAre("LUB"));
	EXPECT_TRUE(hre->getCountriesWithStatus("nonsense").empty());
	EXPECT_EQ("CHI", organizationManager.getOrganization("middle_kingdom")->getLeader());
}

TEST(EU5World_InternationalOrganizationManagerTests, unionsAreLedByTheirRulersCountry)
{
	auto organizationManager = prepOrganizations();
	organizationManager.linkCountries(prepCountries());

	// Magnus is Swedish.
	EXPECT_EQ("SWE", organizationManager.getOrganizations("union")[0]->getLeader());
}

TEST(EU5World_InternationalOrganizationManagerTests, unionsWithoutAnObviousLeaderGoToTheBiggestMember)
{
	auto organizationManager = prepOrganizations();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	organizationManager.linkCountries(prepCountries());
	std::cout.rdbuf(stdOutBuf);

	// The regent of Denmark and Finland belongs to neither. Denmark has 3 locations to Finland's 1.
	EXPECT_EQ("DAN", organizationManager.getOrganizations("union")[1]->getLeader());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Union 54 has no obvious senior partner. Going with the biggest member, DAN."));
}

TEST(EU5World_InternationalOrganizationManagerTests, unionsBecomeAgreementsSeniorFirst)
{
	auto organizationManager = prepOrganizations();
	organizationManager.linkCountries(prepCountries());
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.importUnions(organizationManager);

	const auto& agreements = diplomacyManager.getAgreements();
	ASSERT_EQ(5, agreements.size()); // 2 personal unions, 3 pairs in a marriage of three.
	EXPECT_EQ("union", agreements[0].getAgreementClass());
	EXPECT_EQ("personal_union", agreements[0].getAgreementType());
	EXPECT_EQ("SWE", agreements[0].getFirstTag());
	EXPECT_EQ("NOR", agreements[0].getSecondTag());
	EXPECT_EQ(date("1337.4.1"), agreements[0].getStartDate());
	EXPECT_EQ("DAN", agreements[1].getFirstTag());
	EXPECT_EQ("FIN", agreements[1].getSecondTag());
	EXPECT_EQ("marriage_union", agreements[2].getAgreementType());
	EXPECT_EQ("ARA", agreements[2].getFirstTag());
	EXPECT_EQ("CAS", agreements[2].getSecondTag());
	EXPECT_EQ("ARA", agreements[3].getFirstTag());
	EXPECT_EQ("LEO", agreements[3].getSecondTag());
	EXPECT_EQ("CAS", agreements[4].getFirstTag());
	EXPECT_EQ("LEO", agreements[4].getSecondTag());
}

TEST(EU5World_InternationalOrganizationManagerTests, countriesLearnOfTheirEmpires)
{
	auto organizationManager = prepOrganizations();
	const auto countryManager = prepCountries();
	organizationManager.linkCountries(countryManager);
	countryManager.linkInternationalOrganizations(organizationManager);

	EXPECT_TRUE(countryManager.getCountry("BOH")->isHREmperor());
	EXPECT_TRUE(countryManager.getCountry("BOH")->isInHRE());
	EXPECT_TRUE(countryManager.getCountry("SAX")->isInHRE());
	EXPECT_TRUE(countryManager.getCountry("SAX")->isHREElector());
	EXPECT_FALSE(countryManager.getCountry("SAX")->isHREmperor());
	EXPECT_TRUE(countryManager.getCountry("LUB")->isInHRE());
	EXPECT_FALSE(countryManager.getCountry("LUB")->isHREElector());
	EXPECT_FALSE(countryManager.getCountry("SWE")->isInHRE());
	EXPECT_TRUE(countryManager.getCountry("CHI")->isCelestialEmperor());
	EXPECT_FALSE(countryManager.getCountry("BOH")->isCelestialEmperor());
}

TEST(EU5World_InternationalOrganizationManagerTests, noEmpiresNoEmperors)
{
	const EU5::InternationalOrganizationManager organizationManager;
	const auto countryManager = prepCountries();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	countryManager.linkInternationalOrganizations(organizationManager);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_FALSE(countryManager.getCountry("BOH")->isHREmperor());
	EXPECT_FALSE(countryManager.getCountry("CHI")->isCelestialEmperor());
	EXPECT_THAT(log.str(), testing::HasSubstr("There is no Holy Roman Empire."));
}
