#include "CountryManager/CountryManager.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::DiplomacyManager prepDiplomacy()
{
	std::stringstream input;
	input << "0={ diplomats=4.5 last_peace=1337.4.1 }\n";
	input << "3={\n";
	input << "\tdiplomats=5.3\n";
	input << "\tthreat=2\n";
	input << "\tadequate_rivals=2\n";
	input << "\trivals_2={ list={ { country=4 date=1337.4.1 } { country=99 date=1337.4.1 } } }\n"; // 99 doesn't exist.
	input << "\tenemies={ 4 99 }\n";
	input << "\trelations={ 4={ disposition=domineering } 7={ last_war=1337.4.1 war=3 } }\n";
	input << "}\n";
	input << "dependency={ first=3 second=7 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } } }\n";
	input << "dependency={ first=4 second=99 named_targets={ { flag=subject_type target={ type=subject_type object=tributary } } } }\n"; // dangling.
	input << "dependency={ first=4 }\n";																																 // no second party.
	input << "scripted_mutual={ first=3 second=4 named_targets={ { flag=scripted_relation_type target={ type=relation_type object=alliance } } } }\n";
	input << "scripted_oneway={ first=4 second=7 named_targets={ { flag=scripted_relation_type target={ type=relation_type object=guarantee } } } "
				"start_date=1337.4.1 }\n";
	input << "royal_marriage={ first=3 second=4 named_targets={ { flag=first target={ type=char identity=66 } } { flag=second target={ type=char "
				"identity=1457 } } } }\n";

	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(input);
	return diplomacyManager;
}

EU5::CountryManager prepCountries()
{
	std::stringstream input;
	input << "tags={ 3=SWE 4=DAN 7=FIN }\n";
	input << "database={ 3={ country_name=SWE } 4={ country_name=DAN } 7={ country_name=FIN } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(input);
	return countryManager;
}
} // namespace

TEST(EU5World_AgreementTests, agreementTypeComesFromNamedTargets)
{
	std::stringstream input;
	input << "first=897 second=1951 named_targets={ { flag=subject_type target={ type=subject_type object=vassal } } }\n";
	const EU5::Agreement agreement(input, "dependency");

	EXPECT_EQ("dependency", agreement.getAgreementClass());
	EXPECT_EQ("vassal", agreement.getAgreementType());
	EXPECT_EQ(897, *agreement.getFirstID());
	EXPECT_EQ(1951, *agreement.getSecondID());
}

TEST(EU5World_AgreementTests, agreementTypeDefaultsToClass)
{
	std::stringstream input;
	input << "first=308 second=289 named_targets={ { flag=first target={ type=char identity=66 } } }\n";
	const EU5::Agreement agreement(input, "royal_marriage");

	EXPECT_EQ("royal_marriage", agreement.getAgreementType());
}

TEST(EU5World_AgreementTests, startDateCanBeRead)
{
	std::stringstream input;
	input << "first=761 second=1019 start_date=1337.4.1\n";
	const EU5::Agreement agreement(input, "scripted_oneway");

	EXPECT_EQ(date("1337.4.1"), agreement.getStartDate());
}

TEST(EU5World_DiplomacyManagerTests, agreementsAndRivalsCanBeLoaded)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto diplomacyManager = prepDiplomacy();
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(5, diplomacyManager.getAgreements().size()); // the partyless one is gone.
	EXPECT_EQ("vassal", diplomacyManager.getAgreements()[0].getAgreementType());
	EXPECT_EQ("alliance", diplomacyManager.getAgreements()[2].getAgreementType());
	EXPECT_EQ("guarantee", diplomacyManager.getAgreements()[3].getAgreementType());
	EXPECT_EQ("royal_marriage", diplomacyManager.getAgreements()[4].getAgreementType());
	EXPECT_THAT(diplomacyManager.getRivalIDs().at(3), testing::UnorderedElementsAre(4, 99));
	EXPECT_FALSE(diplomacyManager.getRivalIDs().contains(0));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken dependency agreement is missing a party. Ignoring."));
}

TEST(EU5World_DiplomacyManagerTests, countriesCanBeLinkedAndDanglingOnesDropped)
{
	auto diplomacyManager = prepDiplomacy();

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	diplomacyManager.linkCountries(prepCountries());
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(4, diplomacyManager.getAgreements().size());
	EXPECT_EQ("SWE", diplomacyManager.getAgreements()[0].getFirstTag());
	EXPECT_EQ("FIN", diplomacyManager.getAgreements()[0].getSecondTag());
	EXPECT_THAT(diplomacyManager.getRivals().at("SWE"), testing::UnorderedElementsAre("DAN"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Agreement tributary between 4 and 99 points to a country that doesn't exist. Dropping it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     SWE is rivaling country 99 which doesn't exist. Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 agreements point to countries that don't exist. Dropped them."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 rivalries point to countries that don't exist. Dropped them."));
}

TEST(EU5World_DiplomacyManagerTests, trucesCanBeLoaded)
{
	std::stringstream input;
	input << "3={ relations={\n";
	input << "\t4={ disposition=domineering last_war=1340.1.1 war_score=50 truce=yes }\n"; // 5 years + 10 years * 50% after the war.
	input << "\t7={ last_war=1337.4.1 truce=1345.6.1 }\n";											// says when it ends, and that's that.
	input << "\t9={ last_war=1337.4.1 war_score=9 }\n";												// a war long gone, no truce.
	input << "\t11={ truce=yes }\n";																			// a truce out of thin air.
	input << "} }\n";
	EU5::DiplomacyManager diplomacyManager;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	diplomacyManager.loadDiplomacy(input);
	std::cout.rdbuf(stdOutBuf);

	ASSERT_TRUE(diplomacyManager.getTruceIDs().contains(3));
	const auto& truces = diplomacyManager.getTruceIDs().at(3);
	ASSERT_EQ(2, truces.size());
	EXPECT_EQ(date("1350.1.1"), truces.at(4));
	EXPECT_EQ(date("1345.6.1"), truces.at(7));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country 3 has a truce with 11 but no war to go with it. Ignoring."));
}

TEST(EU5World_DiplomacyManagerTests, trucesCanBeLinked)
{
	std::stringstream input;
	input << "3={ relations={ 4={ truce=1345.6.1 } 99={ truce=1345.6.1 } } }\n"; // 99 is long dead.
	input << "98={ relations={ 3={ truce=1345.6.1 } } }\n";							  // and so is 98.
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.loadDiplomacy(input);
	const auto countryManager = prepCountries();
	diplomacyManager.linkCountries(countryManager);
	countryManager.linkDiplomacy(diplomacyManager);

	ASSERT_EQ(1, diplomacyManager.getTruces().size());
	EXPECT_EQ(date("1345.6.1"), diplomacyManager.getTruces().at("SWE").at("DAN"));
	EXPECT_EQ(date("1345.6.1"), countryManager.getCountry("SWE")->getTruces().at("DAN"));
	EXPECT_TRUE(countryManager.getCountry("DAN")->getTruces().empty());
}

TEST(EU5World_DiplomacyManagerTests, unionsWithoutASeniorAreDissolved)
{
	std::stringstream input;
	input << "database={ 53={ type=union all_members={ 99 98 } } }\n"; // Nobody we know of.
	EU5::InternationalOrganizationManager organizationManager;
	organizationManager.loadOrganizations(input);
	organizationManager.linkCountries(prepCountries());
	EU5::DiplomacyManager diplomacyManager;

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	diplomacyManager.importUnions(organizationManager);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(diplomacyManager.getAgreements().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Union 53 has no senior partner. Dissolving it."));
}

TEST(EU5World_DiplomacyManagerTests, unionsComeWithTagsAndSurviveLinking)
{
	std::stringstream input;
	input << "database={ 54={ type=marriage_union all_members={ 3 4 } } }\n";
	EU5::InternationalOrganizationManager organizationManager;
	organizationManager.loadOrganizations(input);
	const auto countryManager = prepCountries();
	organizationManager.linkCountries(countryManager);
	EU5::DiplomacyManager diplomacyManager;
	diplomacyManager.importUnions(organizationManager);

	diplomacyManager.linkCountries(countryManager);

	ASSERT_EQ(1, diplomacyManager.getAgreements().size());
	const auto& marriageUnion = diplomacyManager.getAgreements()[0];
	EXPECT_EQ("marriage_union", marriageUnion.getAgreementType());
	EXPECT_FALSE(marriageUnion.getFirstID());
	EXPECT_EQ("DAN", marriageUnion.getFirstTag()); // members go by tag.
	EXPECT_EQ("SWE", marriageUnion.getSecondTag());
}
