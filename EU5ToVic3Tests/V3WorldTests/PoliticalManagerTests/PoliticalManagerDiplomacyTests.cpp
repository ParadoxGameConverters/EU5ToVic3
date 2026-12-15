#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "DiplomacyManager/EU5Agreement.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/PoliticalManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <ranges>

namespace
{
const date conversionDate("1337.4.1");

std::shared_ptr<EU5::Country> eu5Country(const std::string& tag, const std::string& script)
{
	std::stringstream input(script);
	auto country = std::make_shared<EU5::Country>(input, 1);
	country->setTag(tag);
	return country;
}

// Every EU5 country maps onto the Vic3 tag of the same name. Landed ones get a substate, and everyone is a recognized country with the
// diplomatic tech, unless the test says otherwise.
V3::PoliticalManager prepPoliticalManager(const std::map<std::string, std::shared_ptr<EU5::Country>>& eu5Countries, const std::set<std::string>& landless = {})
{
	std::stringstream rules;
	for (const auto& tag: eu5Countries | std::views::keys)
		rules << "link = { eu5 = " << tag << " vic3 = " << tag << " }\n";
	const auto countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules(rules);

	std::stringstream diplomaticRules;
	diplomaticRules << "vassal = { vassal }\n";
	diplomaticRules << "tributary = { tributary }\n";
	diplomaticRules << "puppet = { appanage }\n";
	diplomaticRules << "personal_union = { personal_union }\n";
	diplomaticRules << "power_bloc = { hanseatic_member }\n";
	diplomaticRules << "alliance = { alliance }\n";
	diplomaticRules << "defensive_pact = { marriage_union }\n";
	diplomaticRules << "guarantee_independence = { guarantee }\n";
	diplomaticRules << "military_access = { military_access }\n";
	diplomaticRules << "embargo = { embargo_nation }\n";
	diplomaticRules << "10 = { vassal tributary appanage }\n";
	diplomaticRules << "25 = { personal_union royal_marriage }\n";
	diplomaticRules << "50 = { alliance }\n";
	diplomaticRules << "ignore = { trade_access }\n";

	V3::PoliticalManager politicalManager;
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(eu5Countries);
	politicalManager.loadDiplomaticMapperRules(diplomaticRules);
	for (const auto& [tag, country]: politicalManager.getCountries())
	{
		V3::ProcessedData data;
		data.type = "recognized";
		data.techs = {"international_relations"};
		data.adjectivesByLanguage = {{"english", tag + "ish"}};
		data.color = commonItems::Color(std::array{1, 2, 3});
		country->setProcessedData(data);
		if (!landless.contains(tag))
			country->addSubState(std::make_shared<V3::SubState>(std::make_shared<V3::State>(), V3::ProvinceMap{}));
	}
	return politicalManager;
}

EU5::Agreement agreement(const std::string& type, const std::string& first, const std::string& second, const std::string& startDate = "1.1.1")
{
	return EU5::Agreement("test", type, first, second, date(startDate));
}

void setType(const V3::PoliticalManager& politicalManager, const std::string& tag, const std::string& type)
{
	auto data = politicalManager.getCountry(tag)->getProcessedData();
	data.type = type;
	politicalManager.getCountry(tag)->setProcessedData(data);
}
} // namespace

TEST(V3World_PoliticalManagerTests, SubjectsBecomePactsWithOverlordsAndLibertyDesire)
{
	auto politicalManager =
		 prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"FIN", eu5Country("FIN", "liberty_desire = 70")}, {"KAR", eu5Country("KAR", "")}});
	politicalManager.convertDiplomacy({agreement("vassal", "SWE", "FIN", "1300.1.1"), agreement("appanage", "SWE", "KAR")}, conversionDate);

	const auto& agreements = politicalManager.getAgreements();
	ASSERT_EQ(2, agreements.size());
	EXPECT_EQ("puppet", agreements[0].type); // Sweden is recognized, so vassals are puppets.
	EXPECT_EQ("SWE", agreements[0].first);
	EXPECT_EQ("FIN", agreements[0].second);
	EXPECT_EQ(date("1300.1.1"), agreements[0].start_date);
	EXPECT_EQ(20, agreements[0].libertyDesire);			  // 70 in EU5, less Vic3's 50 to begin with.
	EXPECT_EQ(conversionDate, agreements[1].start_date); // EU5 didn't say.
	EXPECT_FALSE(agreements[1].libertyDesire);
	EXPECT_EQ("SWE", politicalManager.getCountry("FIN")->getOverlord());
	EXPECT_EQ("SWE", politicalManager.getCountry("KAR")->getOverlord());
	EXPECT_EQ(10, politicalManager.getCountry("SWE")->getRelations().at("FIN").getRelations());
	EXPECT_EQ(10, politicalManager.getCountry("FIN")->getRelations().at("SWE").getRelations());
	EXPECT_TRUE(politicalManager.getTreaties().empty());
}

TEST(V3World_PoliticalManagerTests, SubjectTypesFollowTheOverlordsWesternization)
{
	auto politicalManager = prepPoliticalManager({{"YUA", eu5Country("YUA", "")},
		 {"KOR", eu5Country("KOR", "")},
		 {"GOR", eu5Country("GOR", "")},
		 {"FRA", eu5Country("FRA", "")},
		 {"BRI", eu5Country("BRI", "")}});
	setType(politicalManager, "YUA", "unrecognized");
	politicalManager.convertDiplomacy({agreement("tributary", "YUA", "KOR"), agreement("appanage", "YUA", "GOR"), agreement("tributary", "FRA", "BRI")},
		 conversionDate);

	const auto& agreements = politicalManager.getAgreements();
	ASSERT_EQ(3, agreements.size());
	EXPECT_EQ("tributary", agreements[0].type);
	EXPECT_EQ("vassal", agreements[1].type);		  // unrecognized overlords have no puppets.
	EXPECT_EQ("protectorate", agreements[2].type); // recognized ones have no tributaries.
}

TEST(V3World_PoliticalManagerTests, PersonalUnionJuniorsLeaveTheRulerToTheirSenior)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"NOR", eu5Country("NOR", "")}});
	politicalManager.convertDiplomacy({agreement("personal_union", "SWE", "NOR")}, conversionDate);

	ASSERT_EQ(1, politicalManager.getAgreements().size());
	EXPECT_EQ("personal_union", politicalManager.getAgreements()[0].type);
	EXPECT_TRUE(politicalManager.getCountry("NOR")->isRulerDeleted());
	EXPECT_FALSE(politicalManager.getCountry("SWE")->isRulerDeleted());
	EXPECT_EQ(25, politicalManager.getCountry("NOR")->getRelations().at("SWE").getRelations());
}

TEST(V3World_PoliticalManagerTests, OneOverlordIsAllASubjectGets)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"NOR", eu5Country("NOR", "")}, {"DAN", eu5Country("DAN", "")}});

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.convertDiplomacy({agreement("personal_union", "SWE", "NOR"), agreement("vassal", "DAN", "NOR"), agreement("vassal", "NOR", "SWE")},
		 conversionDate);
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(1, politicalManager.getAgreements().size());
	EXPECT_EQ("SWE", politicalManager.getCountry("NOR")->getOverlord());
	EXPECT_TRUE(politicalManager.getCountry("SWE")->getOverlord().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     NOR is already a subject of SWE, not making it a puppet of DAN too."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] NOR and SWE would be each other's subjects. Not today."));
}

TEST(V3World_PoliticalManagerTests, LandlessAndUnknownCountriesGetNoAgreements)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"FIN", eu5Country("FIN", "")}}, {"FIN"});
	politicalManager.convertDiplomacy(
		 {agreement("vassal", "SWE", "FIN"), agreement("vassal", "SWE", "XXX"), agreement("alliance", "SWE", "SWE"), agreement("nonsense", "SWE", "FIN")},
		 conversionDate);

	EXPECT_TRUE(politicalManager.getAgreements().empty());
	EXPECT_TRUE(politicalManager.getTreaties().empty());
	EXPECT_TRUE(politicalManager.getCountry("SWE")->getRelations().empty());
	EXPECT_TRUE(politicalManager.getCountry("FIN")->getOverlord().empty());
}

TEST(V3World_PoliticalManagerTests, AgreementsMissingFromTheMapAreWarnedAboutOnce)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"DAN", eu5Country("DAN", "")}});

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.convertDiplomacy({agreement("lunar_pact", "SWE", "DAN"),
													  agreement("lunar_pact", "DAN", "SWE"),
													  agreement("mars_pact", "SWE", "DAN"),
													  agreement("trade_access", "SWE", "DAN"),
													  agreement("royal_marriage", "SWE", "DAN")},
		 conversionDate);
	std::cout.rdbuf(stdOutBuf);

	// Ignored on purpose, or good for relations only: nothing to warn about.
	EXPECT_TRUE(politicalManager.getAgreements().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 2 EU5 agreement types are not in diplomatic_map.txt (lunar_pact and others). Dropped them."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     EU5 agreement mars_pact is not in diplomatic_map.txt."));
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("trade_access")));
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("royal_marriage")));
}

TEST(V3World_PoliticalManagerTests, AlliancesGuaranteesAndAccessBecomeTreaties)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"DAN", eu5Country("DAN", "")}, {"NOR", eu5Country("NOR", "")}});
	politicalManager.convertDiplomacy({agreement("alliance", "SWE", "DAN"),
													  agreement("military_access", "DAN", "SWE", "1330.1.1"),
													  agreement("guarantee", "DAN", "NOR", "1336.1.1"),
													  agreement("embargo_nation", "NOR", "SWE")},
		 conversionDate);

	const auto& treaties = politicalManager.getTreaties();
	ASSERT_EQ(2, treaties.size());
	EXPECT_EQ("SWE", treaties[0].first);
	EXPECT_EQ("DAN", treaties[0].second);
	EXPECT_EQ(date("1330.1.1"), treaties[0].start_date); // the oldest article counts.
	EXPECT_EQ(5, treaties[0].bindingYears);
	EXPECT_THAT(treaties[0].articles, testing::ElementsAre(V3::TreatyArticle{"alliance", "", ""}, V3::TreatyArticle{"military_access", "DAN", "SWE"}));
	EXPECT_TRUE(treaties[0].dlcFeatures.empty());
	EXPECT_EQ("DAN", treaties[1].first);
	EXPECT_EQ("NOR", treaties[1].second);
	EXPECT_THAT(treaties[1].articles, testing::ElementsAre(V3::TreatyArticle{"guarantee_independence", "DAN", "NOR"}));

	// The embargo is a pact still.
	ASSERT_EQ(1, politicalManager.getAgreements().size());
	EXPECT_EQ("embargo", politicalManager.getAgreements()[0].type);
	EXPECT_EQ(50, politicalManager.getCountry("SWE")->getRelations().at("DAN").getRelations());
}

TEST(V3World_PoliticalManagerTests, TheStrongerArticleWins)
{
	auto politicalManager = prepPoliticalManager({{"ARA", eu5Country("ARA", "")}, {"CAS", eu5Country("CAS", "")}, {"LEO", eu5Country("LEO", "")}});
	politicalManager.convertDiplomacy({agreement("marriage_union", "ARA", "CAS"),
													  agreement("alliance", "CAS", "ARA"),	 // pushes out the defensive pact.
													  agreement("guarantee", "ARA", "CAS"), // can't push out anything.
													  agreement("guarantee", "LEO", "CAS"),
													  agreement("marriage_union", "LEO", "CAS")}, // pushes out the guarantee.
		 conversionDate);

	const auto& treaties = politicalManager.getTreaties();
	ASSERT_EQ(2, treaties.size());
	EXPECT_THAT(treaties[0].articles, testing::ElementsAre(V3::TreatyArticle{"alliance", "", ""}));
	EXPECT_THAT(treaties[1].articles, testing::ElementsAre(V3::TreatyArticle{"defensive_pact", "", ""}));
}

TEST(V3World_PoliticalManagerTests, SubjectsSignNoTreaties)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"FIN", eu5Country("FIN", "")}, {"DAN", eu5Country("DAN", "")}});

	politicalManager.convertDiplomacy({agreement("alliance", "DAN", "FIN"), // FIN is Sweden's subject. The vassalage goes first, whatever the order.
													  agreement("vassal", "SWE", "FIN")},
		 conversionDate);

	EXPECT_TRUE(politicalManager.getTreaties().empty());
	EXPECT_EQ(1, politicalManager.getAgreements().size());
}

TEST(V3World_PoliticalManagerTests, TreatiesFromTheSaveNeedNoDiplomaticTech)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "")}, {"SAM", eu5Country("SAM", "")}});
	auto data = politicalManager.getCountry("SAM")->getProcessedData();
	data.techs.clear(); // SAM knows nothing of international relations. Vic3 may dissolve the treaty later, and that's fine.
	politicalManager.getCountry("SAM")->setProcessedData(data);

	politicalManager.convertDiplomacy({agreement("military_access", "SAM", "SWE")}, conversionDate);

	ASSERT_EQ(1, politicalManager.getTreaties().size());
	EXPECT_THAT(politicalManager.getTreaties()[0].articles, testing::ElementsAre(V3::TreatyArticle{"military_access", "SAM", "SWE"}));
}

TEST(V3World_PoliticalManagerTests, GreatPowersWithSubjectsFormPowerBlocs)
{
	auto politicalManager = prepPoliticalManager({{"SWE", eu5Country("SWE", "government = { type = monarchy }")},
		 {"FIN", eu5Country("FIN", "")},
		 {"KAR", eu5Country("KAR", "")},
		 {"LUB", eu5Country("LUB", "")},
		 {"VEN", eu5Country("VEN", "government = { type = republic }")},
		 {"DAL", eu5Country("DAL", "")},
		 {"MIN", eu5Country("MIN", "government = { type = monarchy }")},
		 {"PAW", eu5Country("PAW", "")}});
	for (const auto& tag: {"SWE", "VEN"})
	{
		auto data = politicalManager.getCountry(tag)->getProcessedData();
		data.wasGP = true;
		politicalManager.getCountry(tag)->setProcessedData(data);
	}
	politicalManager.convertDiplomacy({agreement("vassal", "SWE", "FIN", "1320.1.1"),
													  agreement("vassal", "FIN", "KAR", "1300.1.1"), // a subject's subject goes to the top.
													  agreement("hanseatic_member", "SWE", "LUB"),
													  agreement("vassal", "VEN", "DAL"),
													  agreement("vassal", "MIN", "PAW")}, // MIN was no great power.
		 conversionDate);
	politicalManager.createPowerBlocs();

	const auto& blocs = politicalManager.getPowerBlocs();
	ASSERT_EQ(2, blocs.size());
	const auto& swedish = blocs[0];
	EXPECT_EQ("SWE", swedish.owner);
	EXPECT_EQ("SWE_BLOC", swedish.name);
	EXPECT_EQ("identity_sovereign_empire", swedish.identity);
	EXPECT_EQ("principle_vassalization_1", swedish.principle);
	EXPECT_THAT(swedish.dlcPrinciples, testing::UnorderedElementsAre("principle_defensive_cooperation_1"));
	EXPECT_THAT(swedish.members, testing::UnorderedElementsAre("FIN", "KAR", "LUB"));
	EXPECT_EQ(date("1320.1.1"), swedish.start_date);
	EXPECT_EQ(commonItems::Color(std::array{1, 2, 3}), swedish.color);
	EXPECT_EQ("SWEish Grand Coalition", swedish.localizations.at("english"));
	EXPECT_EQ("SWEish Grand Coalition", swedish.localizations.at("german"));
	const auto& venetian = blocs[1];
	EXPECT_EQ("identity_trade_league", venetian.identity);
	EXPECT_EQ("principle_internal_trade_1", venetian.principle);
	EXPECT_THAT(venetian.members, testing::UnorderedElementsAre("DAL"));
}

TEST(V3World_PoliticalManagerTests, TheHolyRomanEmpireIsABlocOfItsOwn)
{
	auto politicalManager = prepPoliticalManager({{"BOH", eu5Country("BOH", "government = { type = monarchy }")},
																	 {"SAX", eu5Country("SAX", "")},
																	 {"BRA", eu5Country("BRA", "")},
																	 {"HOL", eu5Country("HOL", "")},
																	 {"POL", eu5Country("POL", "government = { type = monarchy }")},
																	 {"CLE", eu5Country("CLE", "")}},
		 {"CLE"});
	for (const auto& tag: {"BOH", "SAX", "BRA", "HOL", "CLE"})
	{
		auto data = politicalManager.getCountry(tag)->getProcessedData();
		data.isHREmember = true;
		data.isHREmperor = std::string(tag) == "BOH";
		data.wasGP = true;
		politicalManager.getCountry(tag)->setProcessedData(data);
	}
	politicalManager.convertDiplomacy({agreement("vassal", "BOH", "SAX"), agreement("vassal", "POL", "HOL")}, conversionDate);
	politicalManager.createPowerBlocs(); // Bohemia is a great power with a subject, but in the Empire it's busy enough.

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.createHREPowerBloc(true, true, {{"english", "Holy Roman Empire"}, {"german", "Heiliges Römisches Reich"}});
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(1, politicalManager.getPowerBlocs().size());
	const auto& hre = politicalManager.getPowerBlocs()[0];
	EXPECT_EQ("BOH", hre.owner);
	EXPECT_EQ("HOLY_ROMAN_EMPIRE_BLOC", hre.name);
	EXPECT_EQ("identity_military_treaty_organization", hre.identity); // a decentralized Empire.
	EXPECT_EQ("principle_defensive_cooperation_1", hre.principle);
	EXPECT_THAT(hre.dlcPrinciples, testing::UnorderedElementsAre("principle_police_coordination_2"));
	// Saxony is Bohemia's own, Holland follows Poland out of the Empire, and Cleves has no land.
	EXPECT_THAT(hre.members, testing::UnorderedElementsAre("SAX", "BRA"));
	EXPECT_EQ("Heiliges Römisches Reich", hre.localizations.at("german"));
	EXPECT_EQ("Holy Roman Empire", hre.localizations.at("french"));
	EXPECT_EQ(date("962.2.2"), hre.start_date);
	EXPECT_THAT(log.str(), testing::HasSubstr("HOL is in the HRE, but its overlord POL isn't. It follows its overlord."));
}

TEST(V3World_PoliticalManagerTests, ACentralizedEmpireIsASovereignOne)
{
	auto politicalManager = prepPoliticalManager({{"AUS", eu5Country("AUS", "")}, {"SAX", eu5Country("SAX", "")}});
	for (const auto& tag: {"AUS", "SAX"})
	{
		auto data = politicalManager.getCountry(tag)->getProcessedData();
		data.isHREmember = true;
		data.isHREmperor = std::string(tag) == "AUS";
		politicalManager.getCountry(tag)->setProcessedData(data);
	}
	politicalManager.createHREPowerBloc(true, false, {});

	ASSERT_EQ(1, politicalManager.getPowerBlocs().size());
	EXPECT_EQ("identity_sovereign_empire", politicalManager.getPowerBlocs()[0].identity);
	EXPECT_EQ("principle_vassalization_1", politicalManager.getPowerBlocs()[0].principle);
	EXPECT_THAT(politicalManager.getPowerBlocs()[0].dlcPrinciples, testing::UnorderedElementsAre("principle_defensive_cooperation_2"));
	EXPECT_EQ("Holy Roman Empire", politicalManager.getPowerBlocs()[0].localizations.at("english"));
}

TEST(V3World_PoliticalManagerTests, NoEmperorOrNoMembersMeansNoEmpire)
{
	auto politicalManager = prepPoliticalManager({{"SAX", eu5Country("SAX", "")}, {"AUS", eu5Country("AUS", "")}});
	politicalManager.createHREPowerBloc(false, false, {}); // no HRE at all.
	EXPECT_TRUE(politicalManager.getPowerBlocs().empty());

	auto data = politicalManager.getCountry("SAX")->getProcessedData();
	data.isHREmember = true;
	politicalManager.getCountry("SAX")->setProcessedData(data);
	politicalManager.createHREPowerBloc(true, false, {}); // members, but no emperor.
	EXPECT_TRUE(politicalManager.getPowerBlocs().empty());

	data.isHREmember = false;
	politicalManager.getCountry("SAX")->setProcessedData(data);
	data.isHREmperor = true;
	politicalManager.getCountry("AUS")->setProcessedData(data);
	politicalManager.createHREPowerBloc(true, false, {}); // an emperor of nobody.
	EXPECT_TRUE(politicalManager.getPowerBlocs().empty());
}

TEST(V3World_PoliticalManagerTests, RivalsSourRelationsAndRivalOnlyTheirOwnKind)
{
	const auto swe = eu5Country("SWE", "");
	swe->addRival("DAN");
	swe->addRival("NOV");
	swe->addRival("FIN"); // landless
	swe->addRival("XXX"); // unknown
	auto politicalManager =
		 prepPoliticalManager({{"SWE", swe}, {"DAN", eu5Country("DAN", "")}, {"NOV", eu5Country("NOV", "")}, {"FIN", eu5Country("FIN", "")}}, {"FIN"});
	auto data = politicalManager.getCountry("NOV")->getProcessedData();
	data.westernized = true;
	politicalManager.getCountry("NOV")->setProcessedData(data);

	politicalManager.convertRivals();

	EXPECT_THAT(politicalManager.getCountry("SWE")->getRivals(), testing::UnorderedElementsAre("DAN"));
	EXPECT_EQ(-100, politicalManager.getCountry("SWE")->getRelations().at("DAN").getRelations());
	EXPECT_EQ(-100, politicalManager.getCountry("DAN")->getRelations().at("SWE").getRelations());
	EXPECT_EQ(-100, politicalManager.getCountry("NOV")->getRelations().at("SWE").getRelations()); // no rivalry, but no love lost either.
	EXPECT_FALSE(politicalManager.getCountry("SWE")->getRelations().contains("FIN"));
}

TEST(V3World_PoliticalManagerTests, SubjectsKeepNoRivals)
{
	// Subjects may not start diplomatic plays, so the game breaks their rivalries at once. Bad blood stays.
	const auto swe = eu5Country("SWE", "");
	swe->addRival("DAN");
	const auto fin = eu5Country("FIN", "");
	fin->addRival("NOV");
	auto politicalManager = prepPoliticalManager({{"SWE", swe}, {"DAN", eu5Country("DAN", "")}, {"FIN", fin}, {"NOV", eu5Country("NOV", "")}});
	politicalManager.getCountry("DAN")->setOverlord("NOR");
	politicalManager.getCountry("FIN")->setOverlord("SWE");

	politicalManager.convertRivals();

	EXPECT_TRUE(politicalManager.getCountry("SWE")->getRivals().empty());
	EXPECT_TRUE(politicalManager.getCountry("FIN")->getRivals().empty());
	EXPECT_EQ(-100, politicalManager.getCountry("DAN")->getRelations().at("SWE").getRelations());
	EXPECT_EQ(-100, politicalManager.getCountry("FIN")->getRelations().at("NOV").getRelations());
}

TEST(V3World_PoliticalManagerTests, TrucesRunOnInMonths)
{
	const auto swe = eu5Country("SWE", "");
	swe->addTruce("DAN", date("1340.4.1"));
	swe->addTruce("NOR", date("1337.1.1")); // long over.
	swe->addTruce("FIN", date("1340.4.1")); // landless.
	auto politicalManager =
		 prepPoliticalManager({{"SWE", swe}, {"DAN", eu5Country("DAN", "")}, {"NOR", eu5Country("NOR", "")}, {"FIN", eu5Country("FIN", "")}}, {"FIN"});

	politicalManager.convertTruces(conversionDate);

	EXPECT_THAT(politicalManager.getCountry("SWE")->getTruces(), testing::UnorderedElementsAre(std::pair<const std::string, int>{"DAN", 36}));
}

TEST(V3World_PoliticalManagerTests, DecentralizedNationsDoNoDiplomacy)
{
	const auto swe = eu5Country("SWE", "");
	swe->addRival("SAM");
	swe->addTruce("SAM", date("1340.4.1"));
	auto politicalManager = prepPoliticalManager({{"SWE", swe}, {"SAM", eu5Country("SAM", "")}});
	setType(politicalManager, "SAM", "decentralized");

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	politicalManager.convertDiplomacy({agreement("vassal", "SWE", "SAM"), agreement("alliance", "SAM", "SWE")}, conversionDate);
	politicalManager.convertRivals();
	politicalManager.convertTruces(conversionDate);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(politicalManager.getAgreements().empty());
	EXPECT_TRUE(politicalManager.getTreaties().empty());
	EXPECT_TRUE(politicalManager.getCountry("SWE")->getRelations().empty());
	EXPECT_TRUE(politicalManager.getCountry("SWE")->getRivals().empty());
	EXPECT_TRUE(politicalManager.getCountry("SWE")->getTruces().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("    [INFO] <> 2 EU5 agreements involve countries that are decentralized in Vic3. Dropped them."));
}
