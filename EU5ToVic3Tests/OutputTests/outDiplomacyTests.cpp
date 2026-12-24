#include "Output/outDiplomacy/outDiplomacy.h"
#include "Output/outLocalizations/outLocalizations.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_OutDiplomacyTests, SubjectsAreGuardedAndCarryTheirLibertyDesire)
{
	V3::Agreement puppet("SWE", "FIN", "puppet", date("1300.1.1"));
	puppet.libertyDesire = 20;
	const V3::Agreement union_("SWE", "NOR", "personal_union", date("1300.1.1"));
	const V3::Agreement embargo("NOR", "DAN", "embargo", date("1300.1.1"));
	const V3::Agreement hansa("SWE", "LUB", "power_bloc", date("1300.1.1")); // only a bloc thing, no pact.

	std::stringstream output;
	OUT::outSubjects(output, {puppet, union_, embargo, hansa}, {"puppet", "personal_union"});

	std::stringstream expected;
	expected << "DIPLOMACY = {\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\tcreate_diplomatic_pact = {\n";
	expected << "\t\t\tcountry = c:FIN\n";
	expected << "\t\t\ttype = puppet\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "\tc:FIN ?= {\n";
	expected << "\t\tadd_liberty_desire = 20\n";
	expected << "\t}\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\tcreate_diplomatic_pact = {\n";
	expected << "\t\t\tcountry = c:NOR\n";
	expected << "\t\t\ttype = personal_union\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());

	std::stringstream embargoes;
	OUT::outEmbargoes(embargoes, {puppet, union_, embargo, hansa});
	std::stringstream expectedEmbargoes;
	expectedEmbargoes << "DIPLOMACY = {\n";
	expectedEmbargoes << "\tc:NOR ?= {\n";
	expectedEmbargoes << "\t\tcreate_diplomatic_pact = {\n";
	expectedEmbargoes << "\t\t\tcountry = c:DAN\n";
	expectedEmbargoes << "\t\t\ttype = embargo\n";
	expectedEmbargoes << "\t\t}\n";
	expectedEmbargoes << "\t}\n";
	expectedEmbargoes << "}\n";
	EXPECT_EQ(expectedEmbargoes.str(), embargoes.str());
}

TEST(Output_OutDiplomacyTests, RelationsRivalsAndTrucesGoPerCountry)
{
	auto swe = std::make_shared<V3::Country>();
	swe->setTag("SWE");
	swe->getRelation("DAN").increaseRelations(-100);
	swe->getRelation("FIN").increaseRelations(35);
	swe->setRivals({"DAN"});
	swe->addTruce("DAN", 36);
	auto nobody = std::make_shared<V3::Country>();
	nobody->setTag("NOB");
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"SWE", swe}, {"NOB", nobody}};

	std::stringstream relations;
	OUT::outRelations(relations, countries);
	std::stringstream expectedRelations;
	expectedRelations << "DIPLOMACY = {\n";
	expectedRelations << "\tc:SWE ?= {\n";
	expectedRelations << "\t\tset_relations = { country = c:DAN value = -100 }\n";
	expectedRelations << "\t\tset_relations = { country = c:FIN value = 35 }\n";
	expectedRelations << "\t}\n";
	expectedRelations << "}\n";
	EXPECT_EQ(expectedRelations.str(), relations.str());

	std::stringstream rivals;
	OUT::outRivals(rivals, countries);
	std::stringstream expectedRivals;
	expectedRivals << "DIPLOMACY = {\n";
	expectedRivals << "\tc:SWE ?= {\n";
	expectedRivals << "\t\tcreate_diplomatic_pact = {\n";
	expectedRivals << "\t\t\tcountry = c:DAN\n";
	expectedRivals << "\t\t\ttype = rivalry\n";
	expectedRivals << "\t\t}\n";
	expectedRivals << "\t}\n";
	expectedRivals << "}\n";
	EXPECT_EQ(expectedRivals.str(), rivals.str());

	std::stringstream truces;
	OUT::outTruces(truces, countries);
	std::stringstream expectedTruces;
	expectedTruces << "DIPLOMACY = {\n";
	expectedTruces << "\tc:SWE ?= {\n";
	expectedTruces << "\t\tcreate_bidirectional_truce = {\n";
	expectedTruces << "\t\t\tcountry = c:DAN\n";
	expectedTruces << "\t\t\tmonths = 36\n";
	expectedTruces << "\t\t}\n";
	expectedTruces << "\t}\n";
	expectedTruces << "}\n";
	EXPECT_EQ(expectedTruces.str(), truces.str());
}

TEST(Output_OutDiplomacyTests, RelationsStayWithinVic3sBounds)
{
	V3::Relation relation("DAN");
	relation.increaseRelations(-100);
	relation.increaseRelations(-100);
	EXPECT_EQ(-100, relation.getRelations());
	relation.setRelations(300);
	EXPECT_EQ(100, relation.getRelations());
}

TEST(Output_OutDiplomacyTests, TreatiesListTheirArticlesAndWrapDLCOnes)
{
	V3::Treaty alliance;
	alliance.first = "SWE";
	alliance.second = "DAN";
	alliance.start_date = date("1330.1.1");
	alliance.bindingYears = 5;
	alliance.articles = {{"alliance", "", ""}, {"military_access", "DAN", "SWE"}};
	V3::Treaty investment;
	investment.first = "GBR";
	investment.second = "POR";
	investment.start_date = date("1834.4.22");
	investment.bindingYears = 10;
	investment.articles = {{"foreign_investment_rights", "POR", "GBR"}};
	investment.dlcFeatures = {"foreign_investment", "mp1_treaties"};
	V3::Treaty empty; // whatever was in it fell out.
	empty.first = "AAA";
	empty.second = "BBB";

	std::stringstream output;
	OUT::outTreaties(output, {alliance, investment, empty});

	std::stringstream expected;
	expected << "TREATIES = {\n";
	expected << "\tcreate_treaty = {\n";
	expected << "\t\tfirst_country = c:SWE\n";
	expected << "\t\tsecond_country = c:DAN\n";
	expected << "\n";
	expected << "\t\tis_draft = no\n";
	expected << "\t\tentered_into_force_on = 1330.1.1\n";
	expected << "\t\tbinding_period = { years = 5 }\n";
	expected << "\n";
	expected << "\t\tarticles_to_create = {\n";
	expected << "\t\t\t{\n";
	expected << "\t\t\t\tarticle = alliance\n";
	expected << "\t\t\t}\n";
	expected << "\t\t\t{\n";
	expected << "\t\t\t\tarticle = military_access\n";
	expected << "\t\t\t\tsource_country = c:DAN\n";
	expected << "\t\t\t\ttarget_country = c:SWE\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "\tif = {\n";
	expected << "\t\tlimit = {\n";
	expected << "\t\t\tOR = {\n";
	expected << "\t\t\t\thas_dlc_feature = foreign_investment\n";
	expected << "\t\t\t\thas_dlc_feature = mp1_treaties\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t\tcreate_treaty = {\n";
	expected << "\t\t\tfirst_country = c:GBR\n";
	expected << "\t\t\tsecond_country = c:POR\n";
	expected << "\n";
	expected << "\t\t\tis_draft = no\n";
	expected << "\t\t\tentered_into_force_on = 1834.4.22\n";
	expected << "\t\t\tbinding_period = { years = 10 }\n";
	expected << "\n";
	expected << "\t\t\tarticles_to_create = {\n";
	expected << "\t\t\t\t{\n";
	expected << "\t\t\t\t\tarticle = foreign_investment_rights\n";
	expected << "\t\t\t\t\tsource_country = c:POR\n";
	expected << "\t\t\t\t\ttarget_country = c:GBR\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutDiplomacyTests, PowerBlocsAddFurtherPrinciplesOnlyWithSphereOfInfluence)
{
	auto bloc = V3::PowerBloc("SWE",
		 {"FIN", "LUB"},
		 "identity_sovereign_empire",
		 "SWE_BLOC",
		 "principle_vassalization_1",
		 commonItems::Color(std::array{1, 2, 3}),
		 date("1320.1.1"));
	bloc.dlcPrinciples = {"principle_defensive_cooperation_1"};
	const auto plain = V3::PowerBloc("VEN", {"DAL"}, "identity_trade_league", "VEN_BLOC", "principle_internal_trade_1", std::nullopt, date("1300.1.1"));

	std::stringstream output;
	OUT::outPowerBlocs(output, {bloc, plain});

	std::stringstream expected;
	expected << "POWER_BLOCS = {\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\tcreate_power_bloc = {\n";
	expected << "\t\t\tname = SWE_BLOC\n";
	expected << "\t\t\tmap_color = { 1 2 3 }\n";
	expected << "\t\t\tfounding_date = 1320.1.1\n";
	expected << "\t\t\tidentity = identity_sovereign_empire\n";
	expected << "\t\t\tprinciple = principle_vassalization_1\n";
	expected << "\t\t\t\n";
	expected << "\t\t\tmember = c:FIN\n";
	expected << "\t\t\tmember = c:LUB\n";
	expected << "\t\t}\n";
	expected << "\t\tif = {\n";
	expected << "\t\t\tlimit = {\n";
	expected << "\t\t\t\thas_dlc_feature = power_bloc_features\n";
	expected << "\t\t\t}\n";
	expected << "\t\t\tpower_bloc = {\n";
	expected << "\t\t\t\tadd_principle = principle_defensive_cooperation_1\n";
	expected << "\t\t\t}\n";
	expected << "\t\t}\n";
	expected << "\t}\n\n";
	expected << "\tc:VEN ?= {\n";
	expected << "\t\tcreate_power_bloc = {\n";
	expected << "\t\t\tname = VEN_BLOC\n";
	expected << "\t\t\tfounding_date = 1300.1.1\n";
	expected << "\t\t\tidentity = identity_trade_league\n";
	expected << "\t\t\tprinciple = principle_internal_trade_1\n";
	expected << "\t\t\t\n";
	expected << "\t\t\tmember = c:DAL\n";
	expected << "\t\t}\n";
	expected << "\t}\n\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutDiplomacyTests, PowerBlocsAreNamedInEveryLanguageTheyKnow)
{
	auto bloc = V3::PowerBloc("BOH", {}, "identity_sovereign_empire", "HOLY_ROMAN_EMPIRE_BLOC", "principle_vassalization_1", std::nullopt, date("962.2.2"));
	bloc.localizations = {{"english", "Holy Roman Empire"}, {"german", "Heiliges \"Römisches\" Reich"}};

	std::stringstream english;
	OUT::outPowerBlocLocs(english, "english", {bloc});
	EXPECT_EQ(" HOLY_ROMAN_EMPIRE_BLOC: \"Holy Roman Empire\"\n", english.str());

	std::stringstream german;
	OUT::outPowerBlocLocs(german, "german", {bloc});
	EXPECT_EQ(" HOLY_ROMAN_EMPIRE_BLOC: \"Heiliges 'Römisches' Reich\"\n", german.str());

	std::stringstream french;
	OUT::outPowerBlocLocs(french, "french", {bloc});
	EXPECT_TRUE(french.str().empty());
}

TEST(Output_OutDiplomacyTests, DiplomaticPlaysGoToWarWithTheirBackers)
{
	const V3::DiplomaticPlay conquest{.initiator = "SWE",
		 .target = "DAN",
		 .type = "dp_conquer_state",
		 .initiatorBackers = {"FIN"},
		 .targetBackers = {"NOR", "LUB"}};
	const V3::DiplomaticPlay humiliation{.initiator = "NOV", .target = "TVE", .type = "dp_humiliation"};

	std::stringstream output;
	OUT::outDiplomaticPlays(output, {conquest, humiliation});

	std::stringstream expected;
	expected << "DIPLOMATIC_PLAYS = {\n";
	expected << "\tc:SWE ?= {\n";
	expected << "\t\tcreate_diplomatic_play = {\n";
	expected << "\t\t\ttarget_state = c:DAN.capital\n";
	expected << "\t\t\twar = yes\n";
	expected << "\t\t\ttype = dp_conquer_state\n";
	expected << "\t\t}\n";
	expected << "\t\trandom_diplomatic_play = {\n";
	expected << "\t\t\tlimit = { initiator = c:SWE target = c:DAN }\n";
	expected << "\t\t\tadd_initiator_backers = { c:FIN }\n";
	expected << "\t\t\tadd_target_backers = { c:NOR }\n";
	expected << "\t\t\tadd_target_backers = { c:LUB }\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "\tc:NOV ?= {\n";
	expected << "\t\tcreate_diplomatic_play = {\n";
	expected << "\t\t\ttarget_country = c:TVE\n";
	expected << "\t\t\twar = yes\n";
	expected << "\t\t\ttype = dp_humiliation\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutDiplomacyTests, RevolutionsAreCivilWarsOverTheCapital)
{
	std::stringstream output;
	OUT::outDiplomaticPlays(output, {{.initiator = "REB", .target = "SWE", .type = "dp_revolution"}});

	std::stringstream expected;
	expected << "DIPLOMATIC_PLAYS = {\n";
	expected << "\tc:REB ?= {\n";
	expected << "\t\tcreate_diplomatic_play = {\n";
	expected << "\t\t\ttarget_state = c:SWE.capital\n";
	expected << "\t\t\twar = yes\n";
	expected << "\t\t\tannex_as_civil_war = yes\n";
	expected << "\t\t\ttype = dp_revolution\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutDiplomacyTests, TreatyPortsNameTheCedersPartOfTheState)
{
	V3::Treaty macau;
	macau.first = "CHI";
	macau.second = "POR";
	macau.articles = {{"treaty_port", "CHI", "POR", "STATE_GUANGDONG"}};

	std::stringstream output;
	OUT::outTreaties(output, {macau});

	EXPECT_THAT(output.str(), testing::HasSubstr("\t\t\t\tinputs = { { state = s:STATE_GUANGDONG.region_state:CHI } }\n"));
}
