#include "CountryManager/EU5Country.h"
#include "LawMapper/LawMapper.h"
#include "LawMapper/LawMapping.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
V3::Law makeLaw(const std::string& name,
	 const std::string& group,
	 const int progressiveness,
	 const std::set<std::string>& techs = {},
	 const std::set<std::string>& blockingLaws = {},
	 const std::set<std::string>& requiredLaws = {},
	 const std::set<std::string>& requiredLawsOr = {},
	 const std::string& institution = {})
{
	V3::Law law;
	law.name = name;
	law.group = group;
	law.progressiveness = progressiveness;
	law.requiredTechs = techs;
	law.blockingLaws = blockingLaws;
	law.requiredLaws = requiredLaws;
	law.requiredLawsOr = requiredLawsOr;
	law.institution = institution;
	return law;
}

std::shared_ptr<V3::Country> makeCountry(const std::string& eu5Government, const std::set<std::string>& laws = {}, const std::set<std::string>& techs = {})
{
	// A Swedish monarchy of 1337: feudal, traditional distribution of power, leaning to free subjects.
	std::stringstream input;
	input << "government={ type=" << eu5Government << "\n";
	input << "\timplemented_laws={ distribution_of_power_law={ object=dop_traditional_distribution_of_power } }\n";
	input << "\timplemented_reforms={ { object=alsno_stadga } }\n";
	input << "\timplemented_privileges={ { object=noble_serfdom_rights } }\n";
	input << "\tsocietal_values={ serfdom_vs_free_subjects=50 }\n";
	input << "}\n";
	const auto eu5Country = std::make_shared<EU5::Country>(input, 3);
	eu5Country->setTag("SWE");

	auto country = std::make_shared<V3::Country>();
	country->setTag("SWE");
	country->setSourceCountry(eu5Country);
	for (const auto& law: laws)
		country->addLaw(law);
	for (const auto& tech: techs)
		country->addTech(tech);
	return country;
}
} // namespace

TEST(Mappers_LawMappingTests, MappingVotesWithEveryEU5Concept)
{
	std::stringstream input;
	input << "gov = { monarchy } policies = { by_tradition feudal_de_jure_law } reforms = { alsno_stadga } privileges = { formal_guilds } values = { serfdom }";
	const mappers::LawMapping mapping(input);

	// government type is a fallback, 0.01. Every other match is a full vote.
	EXPECT_DOUBLE_EQ(0.01, mapping.getScore("monarchy", {}));
	EXPECT_DOUBLE_EQ(0, mapping.getScore("republic", {}));
	EXPECT_DOUBLE_EQ(5.01, mapping.getScore("monarchy", {"by_tradition", "feudal_de_jure_law", "alsno_stadga", "formal_guilds", "serfdom", "nonsense"}));
}

TEST(Mappers_LawMapperTests, MostVotesWin)
{
	std::stringstream rules;
	rules << "lawgroup_land_reform = {\n";
	rules << "\tlaw_serfdom = { privileges = { noble_serfdom_rights } }\n";											 // 1 vote
	rules << "\tlaw_peasant_proprietorship = { values = { free_subjects } reforms = { alsno_stadga } }\n"; // 2 votes
	rules << "\tlaw_tenant_farmers = { gov = { monarchy } }\n";															 // a fallback
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_serfdom", makeLaw("law_serfdom", "lawgroup_land_reform", -50)},
		 {"law_peasant_proprietorship", makeLaw("law_peasant_proprietorship", "lawgroup_land_reform", 50)},
		 {"law_tenant_farmers", makeLaw("law_tenant_farmers", "lawgroup_land_reform", 0)}});

	EXPECT_EQ("law_peasant_proprietorship", mapper.grantLawFromGroup("lawgroup_land_reform", *makeCountry("monarchy")));
}

TEST(Mappers_LawMapperTests, DrawGoesToTheLessProgressiveLaw)
{
	std::stringstream rules;
	rules << "lawgroup_land_reform = {\n";
	rules << "\tlaw_serfdom = { privileges = { noble_serfdom_rights } }\n";
	rules << "\tlaw_peasant_proprietorship = { values = { free_subjects } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_serfdom", makeLaw("law_serfdom", "lawgroup_land_reform", -50)},
		 {"law_peasant_proprietorship", makeLaw("law_peasant_proprietorship", "lawgroup_land_reform", 50)}});

	EXPECT_EQ("law_serfdom", mapper.grantLawFromGroup("lawgroup_land_reform", *makeCountry("monarchy")));
}

TEST(Mappers_LawMapperTests, FullDrawGoesByName)
{
	std::stringstream rules;
	rules << "lawgroup_army_model = {\n";
	rules << "\tlaw_professional_army = { privileges = { noble_serfdom_rights } }\n";
	rules << "\tlaw_national_militia = { values = { free_subjects } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_professional_army", makeLaw("law_professional_army", "lawgroup_army_model", 0)},
		 {"law_national_militia", makeLaw("law_national_militia", "lawgroup_army_model", 0)}});

	EXPECT_EQ("law_national_militia", mapper.grantLawFromGroup("lawgroup_army_model", *makeCountry("monarchy")));
}

TEST(Mappers_LawMapperTests, BlockedLawsAreSkipped)
{
	// Parliamentary republic gets the votes, but needs democracy, which we don't have, and can't live with autocracy, which we have.
	std::stringstream rules;
	rules << "lawgroup_governance_principles = {\n";
	rules << "\tlaw_parliamentary_republic = { policies = { dop_traditional_distribution_of_power } }\n";
	rules << "\tlaw_presidential_republic = { reforms = { alsno_stadga } }\n";
	rules << "\tlaw_monarchy = { gov = { monarchy } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions(
		 {{"law_parliamentary_republic", makeLaw("law_parliamentary_republic", "lawgroup_governance_principles", 100, {"democracy"}, {"law_autocracy"})},
			  {"law_presidential_republic", makeLaw("law_presidential_republic", "lawgroup_governance_principles", 100, {"democracy"})},
			  {"law_monarchy", makeLaw("law_monarchy", "lawgroup_governance_principles", 0)}});

	EXPECT_EQ("law_monarchy", mapper.grantLawFromGroup("lawgroup_governance_principles", *makeCountry("monarchy", {"law_autocracy"})));
	EXPECT_EQ("law_presidential_republic",
		 mapper.grantLawFromGroup("lawgroup_governance_principles", *makeCountry("monarchy", {"law_autocracy"}, {"democracy"})));
}

TEST(Mappers_LawMapperTests, LawsForOtherGovernmentsGetNoVotes)
{
	// An 1828 save's Yuan, a monarchy leaning to free subjects, became a parliamentary republic and lost its personal union to that.
	std::stringstream rules;
	rules << "lawgroup_governance_principles = {\n";
	rules << "\tlaw_monarchy = { gov = { monarchy } }\n";
	rules << "\tlaw_parliamentary_republic = { requires_gov = { republic } values = { free_subjects } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_monarchy", makeLaw("law_monarchy", "lawgroup_governance_principles", 0)},
		 {"law_parliamentary_republic", makeLaw("law_parliamentary_republic", "lawgroup_governance_principles", 100)}});

	EXPECT_EQ("law_monarchy", mapper.grantLawFromGroup("lawgroup_governance_principles", *makeCountry("monarchy")));
	EXPECT_EQ("law_parliamentary_republic", mapper.grantLawFromGroup("lawgroup_governance_principles", *makeCountry("republic")));
}

TEST(Mappers_LawMapperTests, LawsBlockingUsAreSkippedToo)
{
	// We have private schools, which can't live with state religion. State religion doesn't know that, but we do.
	std::stringstream rules;
	rules << "lawgroup_church_and_state = {\n";
	rules << "\tlaw_state_religion = { gov = { monarchy } }\n";
	rules << "\tlaw_freedom_of_conscience = {}\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_state_religion", makeLaw("law_state_religion", "lawgroup_church_and_state", 0)},
		 {"law_freedom_of_conscience", makeLaw("law_freedom_of_conscience", "lawgroup_church_and_state", 25)},
		 {"law_private_schools", makeLaw("law_private_schools", "lawgroup_education_system", 25, {}, {"law_state_religion"})}});

	EXPECT_EQ("law_state_religion", mapper.grantLawFromGroup("lawgroup_church_and_state", *makeCountry("monarchy")));
	EXPECT_EQ("law_freedom_of_conscience", mapper.grantLawFromGroup("lawgroup_church_and_state", *makeCountry("monarchy", {"law_private_schools"})));
}

TEST(Mappers_LawMapperTests, OldWorldLawsStayInTheOldWorld)
{
	// Peasant proprietorship is for the old world. Free subjects in a colony get the next best thing.
	std::stringstream rules;
	rules << "lawgroup_land_reform = {\n";
	rules << "\tlaw_peasant_proprietorship = { old_world_only = yes values = { free_subjects } }\n";
	rules << "\tlaw_tenant_farmers = { gov = { monarchy } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_peasant_proprietorship", makeLaw("law_peasant_proprietorship", "lawgroup_land_reform", 25)},
		 {"law_tenant_farmers", makeLaw("law_tenant_farmers", "lawgroup_land_reform", 0)}});

	const auto oldWorld = makeCountry("monarchy");
	const auto newWorld = makeCountry("monarchy");
	newWorld->setOldWorld(false);

	EXPECT_EQ("law_peasant_proprietorship", mapper.grantLawFromGroup("lawgroup_land_reform", *oldWorld));
	EXPECT_EQ("law_tenant_farmers", mapper.grantLawFromGroup("lawgroup_land_reform", *newWorld));
}

TEST(Mappers_LawMapperTests, RequiresLawOrNeedsOneOfItsLaws)
{
	std::stringstream rules;
	rules << "lawgroup_church_and_state = {\n";
	rules << "\tlaw_people_of_the_book = { policies = { dop_traditional_distribution_of_power } }\n";
	rules << "\tlaw_state_religion = { gov = { monarchy republic } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions(
		 {{"law_people_of_the_book", makeLaw("law_people_of_the_book", "lawgroup_church_and_state", -50, {}, {}, {}, {"law_monarchy", "law_theocracy"})},
			  {"law_state_religion", makeLaw("law_state_religion", "lawgroup_church_and_state", -50)}});

	EXPECT_EQ("law_people_of_the_book", mapper.grantLawFromGroup("lawgroup_church_and_state", *makeCountry("monarchy", {"law_monarchy"})));
	EXPECT_EQ("law_state_religion", mapper.grantLawFromGroup("lawgroup_church_and_state", *makeCountry("republic", {"law_presidential_republic"})));
}

TEST(Mappers_LawMapperTests, UnlockingLawsOfOurOwnGroupDontBlockAtGameStart)
{
	// Legacy slavery is enacted out of the slave trade in-game. At start, we just set it.
	std::stringstream rules;
	rules << "lawgroup_slavery = { law_legacy_slavery = { gov = { monarchy } } }\n";
	rules << "lawgroup_citizenship = { law_multicultural = { gov = { monarchy } } law_national_supremacy = {} }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_legacy_slavery", makeLaw("law_legacy_slavery", "lawgroup_slavery", -50, {}, {}, {"law_slave_trade"})},
		 {"law_slave_trade", makeLaw("law_slave_trade", "lawgroup_slavery", -100)},
		 {"law_multicultural", makeLaw("law_multicultural", "lawgroup_citizenship", 75, {}, {}, {"law_slavery_banned"})},
		 {"law_national_supremacy", makeLaw("law_national_supremacy", "lawgroup_citizenship", -25)},
		 {"law_slavery_banned", makeLaw("law_slavery_banned", "lawgroup_slavery", 25)}});

	EXPECT_EQ("law_legacy_slavery", mapper.grantLawFromGroup("lawgroup_slavery", *makeCountry("monarchy")));
	// Unlocking laws of other groups still count: no multiculturalism without banning slavery.
	EXPECT_EQ("law_national_supremacy", mapper.grantLawFromGroup("lawgroup_citizenship", *makeCountry("monarchy", {"law_legacy_slavery"})));
}

TEST(Mappers_LawMapperTests, WithoutVotesTheCheapestLawWins)
{
	// Nobody voted. Local police is the least progressive, but costs an institution. No police it is.
	std::stringstream rules;
	rules << "lawgroup_policing = { law_no_police = {} law_local_police = {} law_dedicated_police = {} }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_no_police", makeLaw("law_no_police", "lawgroup_policing", 0)},
		 {"law_local_police", makeLaw("law_local_police", "lawgroup_policing", -50, {}, {}, {}, {}, "institution_police")},
		 {"law_dedicated_police", makeLaw("law_dedicated_police", "lawgroup_policing", 25, {}, {}, {}, {}, "institution_police")}});

	EXPECT_EQ("law_no_police", mapper.grantLawFromGroup("lawgroup_policing", *makeCountry("monarchy")));
}

TEST(Mappers_LawMapperTests, GarbageIsSurvived)
{
	std::stringstream rules;
	rules << "lawgroup_policing = { law_unknown = { gov = { monarchy } } law_no_police = {} }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_no_police", makeLaw("law_no_police", "lawgroup_policing", 0)}});

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto law = mapper.grantLawFromGroup("lawgroup_policing", *makeCountry("monarchy"));
	const auto noGroup = mapper.grantLawFromGroup("lawgroup_nonsense", *makeCountry("monarchy"));
	const auto noSource = mapper.grantLawFromGroup("lawgroup_policing", V3::Country());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("law_no_police", law);
	EXPECT_FALSE(noGroup);
	EXPECT_FALSE(noSource);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] We're trying to map to law: law_unknown that has no definition! Skipping."));
}

TEST(Mappers_LawMapperTests, CountriesWithALawFromTheGroupGetNothingMore)
{
	std::stringstream rules;
	rules << "lawgroup_slavery = { law_slavery_banned = {} law_legacy_slavery = { gov = { monarchy } } }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_slavery_banned", makeLaw("law_slavery_banned", "lawgroup_slavery", 25)},
		 {"law_legacy_slavery", makeLaw("law_legacy_slavery", "lawgroup_slavery", -50)}});

	EXPECT_FALSE(mapper.grantLawFromGroup("lawgroup_slavery", *makeCountry("monarchy", {"law_slavery_banned"})));
}

TEST(Mappers_LawMapperTests, LawsTheGameHidesFromUsGoToTheirVariants)
{
	// Serfdom is manorialism in Austria and for Romanians, peasant levies the warrior caste for the Japanese.
	std::stringstream rules;
	rules << "lawgroup_land_reform = {\n";
	rules << "\tlaw_serfdom = { not_tags = { AUS } not_cultures = { romanian } values = { free_subjects } }\n";
	rules << "\tlaw_manorialism = { tags = { AUS } cultures = { romanian polish } values = { free_subjects } }\n";
	rules << "}\n";
	rules << "lawgroup_army_model = {\n";
	rules << "\tlaw_peasant_levies = { not_cultures = { japanese } gov = { monarchy } }\n";
	rules << "\tlaw_warrior_caste = { cultures = { japanese } gov = { monarchy } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_serfdom", makeLaw("law_serfdom", "lawgroup_land_reform", -50)},
		 {"law_manorialism", makeLaw("law_manorialism", "lawgroup_land_reform", -50)},
		 {"law_peasant_levies", makeLaw("law_peasant_levies", "lawgroup_army_model", -50)},
		 {"law_warrior_caste", makeLaw("law_warrior_caste", "lawgroup_army_model", -50)}});

	const auto swedes = makeCountry("monarchy");
	swedes->addCulture("swedish");
	const auto austria = makeCountry("monarchy");
	austria->setTag("AUS");
	austria->addCulture("south_german");
	const auto wallachia = makeCountry("monarchy");
	wallachia->addCulture("romanian");
	const auto japan = makeCountry("monarchy");
	japan->addCulture("japanese");

	EXPECT_EQ("law_serfdom", mapper.grantLawFromGroup("lawgroup_land_reform", *swedes));
	EXPECT_EQ("law_manorialism", mapper.grantLawFromGroup("lawgroup_land_reform", *austria));
	EXPECT_EQ("law_manorialism", mapper.grantLawFromGroup("lawgroup_land_reform", *wallachia));
	EXPECT_EQ("law_peasant_levies", mapper.grantLawFromGroup("lawgroup_army_model", *swedes));
	EXPECT_EQ("law_warrior_caste", mapper.grantLawFromGroup("lawgroup_army_model", *japan));
}

TEST(Mappers_LawMapperTests, PeopleOfTheBookIsForMuslimsAndFrontierColonizationForTheFrontier)
{
	std::stringstream rules;
	rules << "lawgroup_church_and_state = {\n";
	rules << "\tlaw_people_of_the_book = { religions = { sunni shiite } values = { free_subjects } }\n";
	rules << "\tlaw_state_religion = { gov = { monarchy } }\n";
	rules << "}\n";
	rules << "lawgroup_colonization = {\n";
	rules << "\tlaw_frontier_colonization = { frontier_only = yes values = { free_subjects } }\n";
	rules << "\tlaw_no_colonial_affairs = { gov = { monarchy } }\n";
	rules << "}\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_people_of_the_book", makeLaw("law_people_of_the_book", "lawgroup_church_and_state", -50)},
		 {"law_state_religion", makeLaw("law_state_religion", "lawgroup_church_and_state", -50)},
		 {"law_frontier_colonization", makeLaw("law_frontier_colonization", "lawgroup_colonization", 0)},
		 {"law_no_colonial_affairs", makeLaw("law_no_colonial_affairs", "lawgroup_colonization", 0)}});

	const auto protestants = makeCountry("monarchy");
	protestants->setReligion("protestant");
	const auto sunnis = makeCountry("monarchy");
	sunnis->setReligion("sunni");
	sunnis->setFrontier(true);

	EXPECT_EQ("law_state_religion", mapper.grantLawFromGroup("lawgroup_church_and_state", *protestants));
	EXPECT_EQ("law_people_of_the_book", mapper.grantLawFromGroup("lawgroup_church_and_state", *sunnis));
	EXPECT_EQ("law_no_colonial_affairs", mapper.grantLawFromGroup("lawgroup_colonization", *protestants));
	EXPECT_EQ("law_frontier_colonization", mapper.grantLawFromGroup("lawgroup_colonization", *sunnis));
}

TEST(Mappers_LawMapperTests, GroupsKeepTheOrderOfTheFile)
{
	std::stringstream rules;
	rules << "lawgroup_slavery = { law_slavery_banned = {} }\n";
	rules << "lawgroup_governance_principles = { law_monarchy = {} }\n";
	rules << "lawgroup_slavery = { law_legacy_slavery = {} }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);

	EXPECT_THAT(mapper.getGroupOrder(), testing::ElementsAre("lawgroup_slavery", "lawgroup_governance_principles"));
}

TEST(Mappers_LawMapperTests, CoastalOnlyGroupsSkipLandlockedCountries)
{
	std::stringstream rules;
	rules << "lawgroup_navy_model = { coastal_only = yes law_merchant_navy = { gov = { monarchy } } }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_merchant_navy", makeLaw("law_merchant_navy", "lawgroup_navy_model", 0)}});

	EXPECT_FALSE(mapper.grantLawFromGroup("lawgroup_navy_model", *makeCountry("monarchy")));
}

TEST(Mappers_LawMapperTests, SocialHierarchyGroupsGoOnlyToTheirHierarchy)
{
	std::stringstream rules;
	rules << "lawgroup_edo_social_system = { social_hierarchy = edo_system law_intermediate_edo_system = { gov = { monarchy } } }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadLawDefinitions({{"law_intermediate_edo_system", makeLaw("law_intermediate_edo_system", "lawgroup_edo_social_system", 0)}});

	const auto country = makeCountry("monarchy");
	EXPECT_FALSE(mapper.grantLawFromGroup("lawgroup_edo_social_system", *country));
	auto data = country->getProcessedData();
	data.socialHierarchy = "edo_system";
	country->setProcessedData(data);
	EXPECT_EQ("law_intermediate_edo_system", mapper.grantLawFromGroup("lawgroup_edo_social_system", *country));
}

TEST(Mappers_LawMapperTests, LiterateFallbacksAndDiscriminationCanBeRead)
{
	std::stringstream rules;
	rules << "lawgroup_education_system = { literate_fallback = law_religious_schools law_no_schools = {} }\n";
	rules << "lawgroup_citizenship = { law_racial_segregation = { discrimination = racial_segregation } law_subjecthood = {} }\n";
	mappers::LawMapper mapper;
	mapper.loadMappingRules(rules);

	EXPECT_EQ("law_religious_schools", mapper.getLiterateFallback("lawgroup_education_system"));
	EXPECT_FALSE(mapper.getLiterateFallback("lawgroup_citizenship"));
	EXPECT_EQ("racial_segregation", mapper.getDiscrimination("law_racial_segregation"));
	EXPECT_FALSE(mapper.getDiscrimination("law_subjecthood"));
	EXPECT_FALSE(mapper.getDiscrimination("law_unknown"));
}
