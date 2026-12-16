#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});

EU5::CoAContext context(const int age, const std::string& government, const std::string& rank = "rank_kingdom", const std::string& theDate = "1337.4.1")
{
	EU5::CoAContext context;
	context.age = age;
	context.governmentType = government;
	context.countryRank = rank;
	context.currentDate = date(theDate);
	return context;
}
} // namespace

TEST(EU5World_FlagDefinitionLoaderTests, loaderDefaultsToEmpty)
{
	const EU5::FlagDefinitionLoader loader;

	EXPECT_TRUE(loader.getFlagDefinitionLists().empty());
	EXPECT_FALSE(loader.getCoAKey("SWE", context(1, "monarchy")));
}

TEST(EU5World_FlagDefinitionLoaderTests, theHighestValidPriorityWins)
{
	std::stringstream input;
	input << "SWE = {\n";
	input << "\tflag_definition = { coa = SWE priority = 1 }\n";
	input << "\tflag_definition = { coa = SWE_quarterly priority = 10 trigger = { coa_def_discovery_age_3_trigger = yes } }\n";
	input << "\tflag_definition = { coa = SWE_cross priority = 50 trigger = { coa_def_reformation_age_4_trigger = yes } }\n";
	input << "\tflag_definition = { coa = SWE_republic priority = 60 trigger = { coa_def_republic_trigger = yes } }\n";
	input << "}\n";
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(input);

	EXPECT_EQ("SWE", loader.getCoAKey("SWE", context(1, "monarchy")));			  // 1337.
	EXPECT_EQ("SWE_quarterly", loader.getCoAKey("SWE", context(3, "monarchy"))); // age of discovery.
	EXPECT_EQ("SWE_cross", loader.getCoAKey("SWE", context(6, "monarchy")));	  // ages count as "this one or later".
	EXPECT_EQ("SWE_republic", loader.getCoAKey("SWE", context(6, "republic")));
	EXPECT_FALSE(loader.getCoAKey("DAN", context(6, "monarchy"))); // no such list.
}

TEST(EU5World_FlagDefinitionLoaderTests, simpleTriggersAreUnderstood)
{
	std::stringstream input;
	input << "TST = {\n";
	input << "\tflag_definition = { coa = plain priority = 1 }\n";
	input << "\tflag_definition = { coa = theocratic priority = 2 trigger = { coa_def_theocracy_trigger = yes } }\n";
	input << "\tflag_definition = { coa = imperial priority = 3 trigger = { coa_def_empire_trigger = yes } }\n";
	input << "\tflag_definition = { coa = baroque priority = 4 trigger = { coa_def_date_after_1600 = yes coa_def_monarchy_trigger = yes } }\n";
	input << "\tflag_definition = { coa = small priority = 5 trigger = { coa_def_duchy_or_higher_trigger = no } }\n";
	input << "}\n";
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(input);

	EXPECT_EQ("plain", loader.getCoAKey("TST", context(1, "monarchy")));
	EXPECT_EQ("theocratic", loader.getCoAKey("TST", context(1, "theocracy")));
	EXPECT_EQ("imperial", loader.getCoAKey("TST", context(1, "theocracy", "rank_empire")));
	EXPECT_EQ("baroque", loader.getCoAKey("TST", context(1, "monarchy", "rank_empire", "1650.1.1")));
	EXPECT_EQ("small", loader.getCoAKey("TST", context(1, "monarchy", "rank_county", "1650.1.1")));
}

TEST(EU5World_FlagDefinitionLoaderTests, revolutionaryRepublicsAreKnownByTheirReform)
{
	std::stringstream input;
	input << "ABA = {\n";
	input << "\tflag_definition = { coa = ABA priority = 1 }\n";
	input << "\tflag_definition = { coa = ABA_revolutionary_republic priority = 200 trigger = { coa_def_revolutionary_republic_trigger = yes } }\n";
	input << "}\n";
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(input);

	auto revolutionary = context(6, "republic");
	revolutionary.reforms = {"privy_council", "revolutionary_republic"};
	auto revolutionaryMonarchy = context(6, "monarchy"); // EU5's trigger asks for the reform, not the government type.
	revolutionaryMonarchy.reforms = {"revolutionary_republic"};

	EXPECT_EQ("ABA", loader.getCoAKey("ABA", context(6, "republic")));
	EXPECT_EQ("ABA_revolutionary_republic", loader.getCoAKey("ABA", revolutionary));
	EXPECT_EQ("ABA_revolutionary_republic", loader.getCoAKey("ABA", revolutionaryMonarchy));
}

TEST(EU5World_FlagDefinitionLoaderTests, triggersWeCantEvaluateAreNeverValid)
{
	// We'd rather use the plain flag than one meant for owning Paris.
	std::stringstream input;
	input << "FRA = {\n";
	input << "\tflag_definition = { coa = FRA priority = 1 }\n";
	input << "\tflag_definition = { coa = FRA_paris priority = 10 trigger = { coa_def_paris_ownership_trigger = yes } }\n";
	input << "\tflag_definition = { coa = FRA_or priority = 20 trigger = { OR = { coa_def_republic_trigger = yes } } }\n";
	input << "\tflag_definition = { coa = FRA_scoped priority = 30 trigger = { scope:actor ?= { has_reform = something } } }\n";
	input << "\tflag_definition = { coa = list \"some_template\" priority = 40 }\n"; // template lists we can't use either.
	input << "}\n";
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(input);

	EXPECT_EQ("FRA", loader.getCoAKey("FRA", context(6, "republic")));
}

TEST(EU5World_FlagDefinitionLoaderTests, includedListsAndDefaultJoinIn)
{
	std::stringstream input;
	input << "DEFAULT = { flag_definition = { coa = everyones_late_flag priority = 100 trigger = { coa_def_revolutions_age_6_trigger = yes } } }\n";
	input << "SHARED = { flag_definition = { coa = shared_flag priority = 5 } }\n";
	input << "LOOP = { includes = TST }\n"; // lists including each other must not hang us.
	input << "TST = { includes = SHARED includes = LOOP flag_definition = { coa = own_flag priority = 1 } }\n";
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(input);

	EXPECT_EQ("shared_flag", loader.getCoAKey("TST", context(1, "monarchy")));
	EXPECT_EQ("everyones_late_flag", loader.getCoAKey("TST", context(6, "monarchy")));
}

TEST(EU5World_FlagDefinitionLoaderTests, flagDefinitionsCanBeLoadedFromInstallation)
{
	EU5::FlagDefinitionLoader loader;
	loader.loadFlagDefinitions(modFS);

	EXPECT_THAT(loader.getFlagDefinitionLists(), testing::UnorderedElementsAre(testing::Key("DEFAULT"), testing::Key("BJA"), testing::Key("ABA")));
	EXPECT_EQ("BJA", loader.getCoAKey("BJA", context(1, "monarchy")));
	EXPECT_EQ("BJA_republic", loader.getCoAKey("BJA", context(1, "republic")));
}
