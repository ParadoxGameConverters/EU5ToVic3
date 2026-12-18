#include "CountryManager/CountryManager.h"
#include "WarManager/WarManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::string participant(int countryID, const std::string& side, const std::string& status = "Active")
{
	return "{ country=" + std::to_string(countryID) + " all_history={ { request={ reason=Target join_type=Always side=" + side +
			 " } joined={ date=1337.4.1 } } } status=" + status + " }";
}
} // namespace

TEST(EU5World_WarTests, warCanBeParsed)
{
	// Crusade at 1337.4.1, trimmed. Primaries come in no particular order in "all".
	std::stringstream input;
	input << "all={\n";
	input << "\t" << participant(250, "Attacker") << "\n";
	input << "\t" << participant(245, "Defender") << "\n";
	input << "\t" << participant(234, "Attacker") << "\n";
	input << "\t" << participant(246, "Defender", "Left") << "\n"; // walked away.
	input << "\t{ country=247 status=Active }\n";						// joined, apparently, but no side.
	input << "}\n";
	input << "original_attacker=234\n";
	input << "original_attacker_target=245\n";
	input << "original_defenders={ 245 }\n";
	input << "take_province={ type=crusade_conquest casus_belli=cb_crusade target={ target_province=2906 target_locations={ 3810 3 } } }\n";
	input << "war_name={ name=CRUSADE_WAR_NAME ordinal=1 bases={ Second=LIT } }\n";
	input << "start_date=1283.1.1\n";
	input << "attacker_losses={ losses={} }\n";
	const EU5::War war(input, 1);

	EXPECT_EQ(1, war.getID());
	EXPECT_EQ("CRUSADE_WAR_NAME", war.getName());
	EXPECT_EQ("cb_crusade", war.getCasusBelli());
	EXPECT_EQ(date("1283.1.1"), war.getStartDate());
	EXPECT_THAT(war.getAttackerIDs(), testing::ElementsAre(234, 250));
	EXPECT_THAT(war.getDefenderIDs(), testing::ElementsAre(245));
}

TEST(EU5World_WarTests, plainWarNameAndSuperiorityCanBeParsed)
{
	std::stringstream input;
	input << "all={ " << participant(1529, "Attacker") << " " << participant(1530, "Defender") << " }\n";
	input << "superiority={ type=superiority casus_belli=cb_scaligeri_war }\n";
	input << "war_name=SCALIGER_WAR_NAME\n";
	const EU5::War war(input, 4);

	EXPECT_EQ("SCALIGER_WAR_NAME", war.getName());
	EXPECT_EQ("cb_scaligeri_war", war.getCasusBelli());
	EXPECT_THAT(war.getAttackerIDs(), testing::ElementsAre(1529));
	EXPECT_THAT(war.getDefenderIDs(), testing::ElementsAre(1530));
}

TEST(EU5World_WarTests, casusBelliIsReadFromEveryWarGoalType)
{
	// War goal types and casus belli as an 1826 save has them.
	for (const auto& [goal, casusBelli]: std::vector<std::pair<std::string, std::string>>{{"independence", "cb_independence_war"},
				{"destroy_army", "cb_sengoku"},
				{"take_capital", "cb_coalition"},
				{"take_country", "cb_imperialism"}})
	{
		std::stringstream input;
		input << goal << "={ type=whatever casus_belli=" << casusBelli << " }\n";
		const EU5::War war(input, 1);

		EXPECT_EQ(casusBelli, war.getCasusBelli()) << goal;
	}
}

TEST(EU5World_WarTests, revoltsCanBeParsed)
{
	// A civil war in an 1828 save, trimmed. It has no war goal.
	std::stringstream input;
	input << "all={ " << participant(50334385, "Attacker") << " " << participant(83887829, "Defender") << " }\n";
	input << "has_civil_war=yes\n";
	input << "revolt=yes\n";
	input << "war_name={ name=CIVIL_WAR_NAME }\n";
	const EU5::War revolt(input, 2298478660);
	std::stringstream plainInput("superiority={ casus_belli=cb_none }");
	const EU5::War plain(plainInput, 4);

	EXPECT_TRUE(revolt.isRevolt());
	EXPECT_TRUE(revolt.getCasusBelli().empty());
	EXPECT_FALSE(plain.isRevolt());
}

TEST(EU5World_WarManagerTests, warsCanBeLoadedAndLinked)
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={ all={ " << participant(3, "Attacker") << " " << participant(4, "Defender") << " " << participant(99, "Defender") << " } }\n";
	input << "\t1={ all={ " << participant(3, "Attacker") << " " << participant(98, "Defender") << " } war_name=LOST_WAR }\n"; // no defenders left.
	input << "\t2=none\n";
	input << "}\n";
	EU5::WarManager warManager;
	warManager.loadWars(input);
	EXPECT_EQ(2, warManager.getWars().size());

	std::stringstream countryInput;
	countryInput << "tags={ 3=SWE 4=DAN }\n";
	countryInput << "database={ 3={ country_name=SWE } 4={ country_name=DAN } }\n";
	EU5::CountryManager countryManager;
	countryManager.loadCountries(countryInput);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	warManager.linkCountries(countryManager);
	std::cout.rdbuf(stdOutBuf);

	ASSERT_EQ(1, warManager.getWars().size());
	EXPECT_THAT(warManager.getWars().at(0)->getAttackers(), testing::ElementsAre("SWE"));
	EXPECT_THAT(warManager.getWars().at(0)->getDefenders(), testing::ElementsAre("DAN"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     War 0 has defender 99, who doesn't exist or died. Ignoring."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     War 1 (LOST_WAR) is missing a side. Calling it off."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[INFO] <> 1 wars updated, 1 called off for want of a side."));
}

TEST(EU5World_WarManagerTests, lateGameWarIDsPastIntAreLoaded)
{
	// EU5 keeps a generation in the high bits of war IDs. By 1826 they're well past what an int holds.
	std::stringstream input;
	input << "database={\n";
	input << "\t2348810240={ all={ " << participant(3, "Attacker") << " " << participant(4, "Defender") << " } }\n";
	input << "\t2214592513=none\n";
	input << "}\n";
	EU5::WarManager warManager;
	warManager.loadWars(input);

	ASSERT_EQ(1, warManager.getWars().size());
	EXPECT_EQ(2348810240, warManager.getWars().begin()->second->getID());
}
