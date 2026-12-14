#include "CountryManager/EU5Country.h"
#include "ProvinceManager/EU5Location.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CountryTests, primitivesDefaultToBlank)
{
	const EU5::Country country;

	EXPECT_TRUE(country.getTag().empty());
	EXPECT_EQ(0, country.getID());
	EXPECT_TRUE(country.getName("english").empty());
	EXPECT_TRUE(country.getFlags().empty());
	EXPECT_TRUE(country.getReforms().empty());
	EXPECT_TRUE(country.getPrimaryCulture().empty());
	EXPECT_TRUE(country.getReligion().empty());
	EXPECT_FALSE(country.getPrimaryCultureID());
	EXPECT_FALSE(country.getReligionID());
	EXPECT_FALSE(country.getCapitalID());
	EXPECT_FALSE(country.getRulerID());
	EXPECT_FALSE(country.getColor());
	EXPECT_TRUE(country.getLaws().empty());
	EXPECT_TRUE(country.getOverlord().empty());
	EXPECT_FALSE(country.hasCores());
}

TEST(EU5World_CountryTests, missingNameLanguagesDefaultToEnglish)
{
	EU5::Country country("SWE", 7);
	country.setLocalizationName("english", "Sweden");
	country.setLocalizationName("german", "Schweden");
	country.setLocalizationAdjective("english", "Swedish");

	EXPECT_EQ("Schweden", country.getName("german"));
	EXPECT_EQ("Sweden", country.getName("french"));
	EXPECT_EQ("Swedish", country.getAdjective("german"));
}

TEST(EU5World_CountryTests, saveCountryCanBeParsed)
{
	// Sweden at 1337.4.1, trimmed to the bone. Note no tag inside; CountryManager hands it over from countries={ tags={} }.
	std::stringstream input;
	input << "country_name=SWE\n";
	input << "flag=SWE\n";
	input << "definition=SWE\n";
	input << "type=location\n";
	input << "historical=SWE\n";
	input << "level=2\n";
	input << "country_type=Real\n";
	input << "score={ score_place=1623 score_rating={ ADM=3.52557 } }\n";
	input << "currency_data={ sailors=0.264 gold=284.85739 stability=29.8987 prestige=19.875 }\n";
	input << "country_rank_history={ { country_rank=rank_duchy } { country_rank=rank_kingdom } }\n"; // last one is current.
	input << "government={\n";
	input << "\ttype=monarchy\n";
	input << "\their_selection=cognatic_primogeniture\n";
	input << "\truler=12\n";
	input << "\tconsort=1601\n";
	input << "\their=13\n";
	input << "\tparliament={ parliament_type=estate_parliament }\n";
	input << "\timplemented_laws={\n";
	input << "\t\tfeudal_de_jure_law={ date=1333.4.1 days=730 object=by_tradition }\n";
	input << "\t\tmarriage_law={ date=1333.4.1 days=730 object=monogamous_marriage }\n";
	input << "\t}\n";
	input << "\timplemented_privileges={ { date=1333.4.1 days=730 object=auxilium_et_consilium } { object=nobles_land_rights } }\n";
	input << "\tsocietal_values={ centralization_vs_decentralization=25 mercantilism_vs_free_trade=-999 }\n";
	input << "\testates={ crown_estate=24 nobles_estate=25 }\n";
	input << "\timplemented_reforms={ { date=1333.4.1 days=730 object=alsno_stadga } }\n";
	input << "}\n";
	input << "primary_culture=1851\n";
	input << "accepted_cultures={ 1001 1852 }\n";
	input << "tolerated_cultures={ 1002 1006 1004 }\n";
	input << "primary_religion=12\n";
	input << "provinces={ 0 1 2 }\n";
	input << "court_language=swedish_dialect\n";
	input << "color=rgb { 0 104 166 }\n";
	input << "great_power_rank=27\n";
	input << "capital=1\n";
	input << "last_months_population=602.201\n";
	input << "last_month_gold_income=61.5\n";
	input << "institutions={ feudalism=yes legalism=yes }\n";
	input << "researched_advances={ written_alphabet=yes mapmaking=yes }\n";
	input << "starting_technology_level=3\n";
	input << "variables={ data={ { flag=auto_coin_minting data={ type=value identity=100000 } } } }\n";
	input << "owned_locations={ 1 2 8 }\n";
	input << "core_locations={ 1 2 8 }\n";
	input << "proximity_persistent_cache={ 1={ proximity_propagation=21.64675 } }\n";
	const EU5::Country country(input, 3);

	EXPECT_EQ(3, country.getID());
	EXPECT_TRUE(country.getTag().empty());
	EXPECT_EQ("SWE", country.getNameKey());
	EXPECT_EQ("SWE", country.getFlagKey());
	EXPECT_EQ("SWE", country.getDefinition());
	EXPECT_EQ("Real", country.getCountryType());
	EXPECT_EQ("rank_kingdom", country.getCountryRank());
	EXPECT_EQ(1623, country.getScorePlace());
	EXPECT_NEAR(284.85739, country.getGold(), 0.00001);
	EXPECT_DOUBLE_EQ(61.5, country.getMonthlyGoldIncome());
	EXPECT_NEAR(29.8987, country.getStability(), 0.00001);
	EXPECT_NEAR(19.875, country.getPrestige(), 0.00001);
	EXPECT_EQ("monarchy", country.getGovernmentType());
	EXPECT_EQ("cognatic_primogeniture", country.getHeirSelection());
	EXPECT_EQ(12, *country.getRulerID());
	EXPECT_EQ(13, *country.getHeirID());
	EXPECT_EQ(1601, *country.getConsortID());
	EXPECT_EQ("by_tradition", country.getLaws().at("feudal_de_jure_law"));
	EXPECT_EQ("monogamous_marriage", country.getLaws().at("marriage_law"));
	EXPECT_THAT(country.getPrivileges(), testing::UnorderedElementsAre("auxilium_et_consilium", "nobles_land_rights"));
	EXPECT_THAT(country.getReforms(), testing::UnorderedElementsAre("alsno_stadga"));
	EXPECT_EQ(25, country.getSocietalValues().at("centralization_vs_decentralization"));
	EXPECT_EQ(-999, country.getSocietalValues().at("mercantilism_vs_free_trade"));
	EXPECT_EQ(1851, *country.getPrimaryCultureID());
	EXPECT_THAT(country.getAcceptedCultureIDs(), testing::UnorderedElementsAre(1001, 1852));
	EXPECT_THAT(country.getToleratedCultureIDs(), testing::UnorderedElementsAre(1002, 1006, 1004));
	EXPECT_EQ(12, *country.getReligionID());
	EXPECT_EQ("swedish_dialect", country.getCourtLanguage());
	EXPECT_EQ(commonItems::Color(std::array{0, 104, 166}), *country.getColor());
	EXPECT_EQ(27, country.getGreatPowerRank());
	EXPECT_EQ(1, *country.getCapitalID());
	EXPECT_NEAR(602.201, country.getPopulation(), 0.00001);
	EXPECT_THAT(country.getInstitutions(), testing::UnorderedElementsAre("feudalism", "legalism"));
	EXPECT_THAT(country.getAdvances(), testing::UnorderedElementsAre("written_alphabet", "mapmaking"));
	EXPECT_EQ(3, country.getStartingTechLevel());
	EXPECT_THAT(country.getFlags(), testing::UnorderedElementsAre("auto_coin_minting"));
	EXPECT_THAT(country.getOwnedLocationIDs(), testing::ElementsAre(1, 2, 8));
	EXPECT_THAT(country.getCoreLocationIDs(), testing::UnorderedElementsAre(1, 2, 8));
	EXPECT_TRUE(country.hasCores());
}

TEST(EU5World_CountryTests, brokenSocietalValuesAndColorsAreSkipped)
{
	std::stringstream input;
	input << "government={ societal_values={ centralization_vs_decentralization=lots land_vs_naval=-10 } }\n";
	input << "color=map_SWE\n"; // a named color we can't know about at this point.
	const EU5::Country country(input, 3);

	EXPECT_FALSE(country.getSocietalValues().contains("centralization_vs_decentralization"));
	EXPECT_EQ(-10, country.getSocietalValues().at("land_vs_naval"));
	EXPECT_FALSE(country.getColor());
}

TEST(EU5World_CountryTests, formedCountriesKeepTheirNamesAndEverythingElse)
{
	// Great Britain was England once. Its name comes in a block, and the rest of the country must not get lost behind it.
	std::stringstream input;
	input << "country_name={ name=\"GBR\" key={ Adjective=\"GBR_ADJ\" } }\n";
	input << "flag=GBR definition=ENG primary_culture=463 primary_religion=7 researched_advances={ printing_press=yes }\n";
	const EU5::Country country(input, 289);

	EXPECT_EQ("GBR", country.getNameKey());
	EXPECT_EQ("GBR_ADJ", country.getAdjectiveKey());
	EXPECT_EQ(463, *country.getPrimaryCultureID());
	EXPECT_EQ(7, *country.getReligionID());
	EXPECT_THAT(country.getAdvances(), testing::UnorderedElementsAre("printing_press"));
}

TEST(EU5World_CountryTests, renamedCountriesGoByTheirOverrides)
{
	// Japanese provinces turned countries are named after their provinces.
	std::stringstream input;
	input << "country_name={ name=\"AKM\" override_name=\"kazusa_province\" override_adj=\"kazusa_province\" }\n";
	const EU5::Country country(input, 5);

	EXPECT_EQ("kazusa_province", country.getNameKey());
	EXPECT_EQ("kazusa_province", country.getAdjectiveKey());
}

TEST(EU5World_CountryTests, countriesNamedAfterDynastiesGoByTheirOwnNameAndKeepEverythingElse)
{
	// Anenokoji is ruled by the Ko, and named after them through a localization structure instead of a loc key.
	std::stringstream input;
	input << "country_name={\n";
	input << "\tname=\"AKJ\"\n";
	input << "\toverride_name={ key=\"game_dynasty_name_struct_notooltip\" variables={ { key=\"PREFIX\" } { key=\"NAME\" value={ key=\"Ko\" text=no } } { "
				"key=\"SUFFIX\" value=\"descendant_suffix_japanese\" } } }\n";
	input << "\toverride_adj={ key=\"game_dynasty_name_struct_notooltip\" variables={ { key=\"PREFIX\" } { key=\"NAME\" value={ key=\"Ko\" text=no } } { "
				"key=\"SUFFIX\" value=\"descendant_suffix_japanese\" } } }\n";
	input << "}\n";
	input << "flag=kou_dynasty definition=AKJ primary_culture=686 primary_religion=2 capital=9250\n";
	const EU5::Country country(input, 656);

	EXPECT_EQ("AKJ", country.getNameKey());
	EXPECT_TRUE(country.getAdjectiveKey().empty());
	EXPECT_EQ("kou_dynasty", country.getFlagKey());
	EXPECT_EQ("AKJ", country.getDefinition());
	EXPECT_EQ(686, *country.getPrimaryCultureID());
	EXPECT_EQ(2, *country.getReligionID());
	EXPECT_EQ(9250, *country.getCapitalID());
}

TEST(EU5World_CountryTests, plainNamesHaveNoAdjectiveKey)
{
	std::stringstream input;
	input << "country_name=\"SWE\"\n";
	const EU5::Country country(input, 3);

	EXPECT_EQ("SWE", country.getNameKey());
	EXPECT_TRUE(country.getAdjectiveKey().empty());
	EXPECT_TRUE(country.getPlayerGivenName().empty());
}

TEST(EU5World_CountryTests, namesThePlayerTypedInAreRead)
{
	// EU5 named the colony after the Nomlaki, and the player renamed it to Polish California.
	std::stringstream input;
	input << "country_name={ name=\"nomlaki_province\" key={ Custom_Name=\"Polish California\" } } primary_culture=463\n";
	const EU5::Country country(input, 1);

	EXPECT_EQ("Polish California", country.getPlayerGivenName());
	EXPECT_EQ("nomlaki_province", country.getNameKey()); // still there, should anyone need it.
	EXPECT_EQ(463, *country.getPrimaryCultureID());
}

TEST(EU5World_CountryTests, aNameThePlayerTypedInBeatsEveryLocalizationAndDoublesAsTheAdjective)
{
	std::stringstream input;
	input << "country_name={ name=\"nomlaki_province\" key={ Custom_Name=\"Polish California\" } }\n";
	EU5::Country country(input, 1);
	country.setLocalizationName("english", "Nomlaki");
	country.setLocalizationName("french", "Nomlaki");
	country.setLocalizationAdjective("english", "Nomlaki");

	country.applyPlayerGivenName();

	EXPECT_EQ("Polish California", country.getName("english"));
	EXPECT_EQ("Polish California", country.getName("french"));
	EXPECT_EQ("Polish California", country.getName("german")); // through english.
	EXPECT_EQ("Polish California", country.getAdjective("english"));
}

TEST(EU5World_CountryTests, aRenamedCountryWithAnAdjectiveOfItsOwnKeepsIt)
{
	std::stringstream input;
	input << "country_name={ name=\"GBR\" key={ Custom_Name=\"Albion\" Adjective=\"GBR_ADJ\" } }\n";
	EU5::Country country(input, 289);
	country.setLocalizationName("english", "Great Britain");
	country.setLocalizationAdjective("english", "British");

	country.applyPlayerGivenName();

	EXPECT_EQ("Albion", country.getName("english"));
	EXPECT_EQ("British", country.getAdjective("english"));
}

TEST(EU5World_CountryTests, countriesThePlayerLeftAloneKeepTheirLocalizations)
{
	std::stringstream input;
	input << "country_name=\"SWE\"\n";
	EU5::Country country(input, 3);
	country.setLocalizationName("english", "Sweden");
	country.setLocalizationAdjective("english", "Swedish");

	country.applyPlayerGivenName();

	EXPECT_EQ("Sweden", country.getName("english"));
	EXPECT_EQ("Swedish", country.getAdjective("english"));
}

namespace
{
std::shared_ptr<EU5::Location> prepLocation(const int id, const std::string& data, const std::vector<std::string>& pops)
{
	auto location = std::make_shared<EU5::Location>(id, "loc" + std::to_string(id));
	std::stringstream input(data);
	location->parseData(input);
	for (const auto& popData: pops)
	{
		std::stringstream popInput(popData);
		location->addPop(EU5::Pop(popInput));
	}
	return location;
}
} // namespace

TEST(EU5World_CountryTests, literacyIsThatOfOurPeopleWeightedBySize)
{
	EU5::Country country("SWE", 3);
	country.addLocation(prepLocation(1, "development = 20", {"size = 3 literacy = 10", "size = 1 literacy = 50"}));
	country.addLocation(prepLocation(2, "development = 10", {"size = 0 literacy = 100", "size = 2 literacy = 250"})); // nobody, and a liar.

	// (3*10 + 1*50 + 2*100) / 6. A literacy over 100 is 100.
	EXPECT_NEAR(280.0 / 6, country.getLiteracy(), 0.0001);
	EXPECT_DOUBLE_EQ(15, country.getAverageDevelopment());
}

TEST(EU5World_CountryTests, countryWithoutPeopleIsIlliterateAndUndeveloped)
{
	const EU5::Country country("SWE", 3);

	EXPECT_DOUBLE_EQ(0, country.getLiteracy());
	EXPECT_DOUBLE_EQ(0, country.getAverageDevelopment());
}

TEST(EU5World_CountryTests, rawMaterialsCanBePinged)
{
	EU5::Country country("CHI", 3);
	country.addLocation(prepLocation(1, "raw_material = silk", {}));
	country.addLocation(prepLocation(2, "raw_material = clay", {}));

	EXPECT_TRUE(country.ownsRawMaterial("silk"));
	EXPECT_FALSE(country.ownsRawMaterial("wine"));
}

TEST(EU5World_CountryTests, societalValuesLeanOnlyWhenTheyLeanFarEnough)
{
	std::stringstream input;
	input << "government={ societal_values={ serfdom_vs_free_subjects=-60 centralization_vs_decentralization=85 ";
	input << "spiritualist_vs_humanist=10 mercantilism_vs_free_trade=-999 broken=-50 } }\n";
	const EU5::Country country(input, 3);

	// a little humanist is not humanist, -999 is "doesn't apply to us", and a value without a _vs_ is no value.
	EXPECT_THAT(country.getSocietalValueLeanings(), testing::UnorderedElementsAre("serfdom", "decentralization"));
}

TEST(EU5World_CountryTests, governmentElementsBagEverythingAboutOurGovernment)
{
	std::stringstream input;
	input << "government={ type=monarchy\n";
	input << "\timplemented_laws={ feudal_de_jure_law={ date=1333.4.1 object=by_tradition } }\n";
	input << "\timplemented_reforms={ { date=1333.4.1 object=alsno_stadga } }\n";
	input << "\timplemented_privileges={ { date=1333.4.1 object=auxilium_et_consilium } }\n";
	input << "\tsocietal_values={ aristocracy_vs_plutocracy=-75 }\n";
	input << "}\n";
	const EU5::Country country(input, 3);

	EXPECT_THAT(country.getGovernmentElements(),
		 testing::UnorderedElementsAre("monarchy", "feudal_de_jure_law", "by_tradition", "alsno_stadga", "auxilium_et_consilium", "aristocracy"));
}

TEST(EU5World_CountryTests, greatPowersAreTheTopEight)
{
	std::stringstream gp("great_power_rank=8");
	std::stringstream notGP("great_power_rank=9");
	std::stringstream unranked("");

	EXPECT_TRUE(EU5::Country(gp, 1).isGP());
	EXPECT_FALSE(EU5::Country(notGP, 2).isGP());
	EXPECT_FALSE(EU5::Country(unranked, 3).isGP());
}

TEST(EU5World_CountryTests, peersMergingAverageTheirTechsByLand)
{
	EU5::Country bavaria("BAV", 1);
	bavaria.setTechs(10, 20, 30);
	bavaria.addLocation(prepLocation(1, "", {}));
	bavaria.addLocation(prepLocation(2, "", {}));
	bavaria.addLocation(prepLocation(3, "", {}));
	EU5::Country nuremberg("NUR", 2);
	nuremberg.setTechs(50, 60, 70);
	nuremberg.addLocation(prepLocation(4, "", {}));
	bavaria.setDebt(100);
	nuremberg.setDebt(25);
	nuremberg.setCredit(10);

	bavaria.eatCountry(nuremberg);

	EXPECT_DOUBLE_EQ(125, bavaria.getDebt()); // their loans are ours now, and so is what they lent.
	EXPECT_DOUBLE_EQ(10, bavaria.getCredit());

	// Three parts Bavaria, one part Nuremberg.
	EXPECT_DOUBLE_EQ(20, bavaria.getAdmTech());
	EXPECT_DOUBLE_EQ(30, bavaria.getDipTech());
	EXPECT_DOUBLE_EQ(40, bavaria.getMilTech());
	EXPECT_EQ(4, bavaria.getLocations().size());
}

TEST(EU5World_CountryTests, eatingOurOwnSubjectKeepsOurTechs)
{
	EU5::Country portugal("POR", 1);
	portugal.setTechs(50, 60, 70);
	portugal.addLocation(prepLocation(1, "", {}));
	EU5::Country colony("CNA", 2);
	colony.setOverlord("POR", "colonial_nation");
	colony.setTechs(10, 20, 30);
	colony.addLocation(prepLocation(2, "", {}));
	colony.addLocation(prepLocation(3, "", {}));
	colony.addLocation(prepLocation(4, "", {}));

	portugal.eatCountry(colony);

	EXPECT_DOUBLE_EQ(50, portugal.getAdmTech());
	EXPECT_DOUBLE_EQ(60, portugal.getDipTech());
	EXPECT_DOUBLE_EQ(70, portugal.getMilTech());
	EXPECT_EQ(4, portugal.getLocations().size());
}

TEST(EU5World_CountryTests, colonialSubjectsAreColonies)
{
	EU5::Country colony("CNA", 1);
	colony.setOverlord("CAS", "colonial_nation");
	EU5::Country vassal("NAV", 2);
	vassal.setOverlord("CAS", "vassal");

	EXPECT_TRUE(colony.isColony());
	EXPECT_FALSE(vassal.isColony());
}
