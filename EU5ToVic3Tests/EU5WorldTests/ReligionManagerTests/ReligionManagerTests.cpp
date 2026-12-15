#include "ReligionLoader/ReligionLoader.h"
#include "ReligionManager/ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::ReligionManager prepReligions()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t12={\n";
	input << "\t\tname=catholic\n";
	input << "\t\tkey=catholic\n";
	input << "\t\ticon=catholic\n";
	input << "\t\tindex=12\n";
	input << "\t\tdefinition=catholic\n";
	input << "\t\tcolor=rgb { 178 127 0 }\n";
	input << "\t\tgroup=christian\n";
	input << "\t\tlanguage=church_dialect\n";
	input << "\t\trelation={ bogomilism=enemy orthodox=kindred }\n";
	input << "\t\ttimed_modifiers={ timed_modifiers={ { modifier=limited_indulgences_religion start_date=1000.1.1 } } }\n";
	input << "\t}\n";
	input << "\t13={ name=kalevan_usko definition=kalevan_usko group=finnic_pagan }\n"; // from a mod that's gone.
	input << "\t14={ group=christian }\n";																// nothing to call it by.
	input << "\t15=none\n";
	input << "}\n";
	input << "schools={ 0={ name=hanafi_school } }\n";
	input << "map={ 1=12 }\n";

	EU5::ReligionManager religionManager;
	religionManager.loadReligions(input);
	return religionManager;
}
} // namespace

TEST(EU5World_SaveReligionTests, primitivesDefaultToBlank)
{
	const EU5::SaveReligion religion;

	EXPECT_EQ(0, religion.getID());
	EXPECT_TRUE(religion.getName().empty());
	EXPECT_TRUE(religion.getDefinition().empty());
	EXPECT_TRUE(religion.getGroup().empty());
	EXPECT_TRUE(religion.getLanguage().empty());
	EXPECT_FALSE(religion.getColor());
	EXPECT_FALSE(religion.isFromMissingMod());
}

TEST(EU5World_ReligionManagerTests, religionsCanBeLoaded)
{
	const auto religionManager = prepReligions();

	EXPECT_EQ(2, religionManager.getReligions().size());
	const auto& catholic = religionManager.getReligion(12);
	ASSERT_NE(nullptr, catholic);
	EXPECT_EQ("catholic", catholic->getName());
	EXPECT_EQ("catholic", catholic->getDefinition());
	EXPECT_EQ("christian", catholic->getGroup());
	EXPECT_EQ("church_dialect", catholic->getLanguage());
	EXPECT_EQ(commonItems::Color(std::array{178, 127, 0}), *catholic->getColor());
	EXPECT_EQ("catholic", *religionManager.getReligionName(12));
	EXPECT_FALSE(religionManager.getReligionName(14));
	EXPECT_FALSE(religionManager.getReligionName(15));
}

TEST(EU5World_ReligionManagerTests, religionsStemmingFromNothingKnownComeFromMissingMods)
{
	const auto religionManager = prepReligions();
	std::stringstream input;
	input << "catholic = { group = christian }\n";
	EU5::ReligionLoader religionLoader;
	religionLoader.loadReligions(input, commonItems::Color::Factory());

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	religionManager.flagReligionsFromMissingMods(religionLoader);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_FALSE(religionManager.getReligion(12)->isFromMissingMod());
	EXPECT_TRUE(religionManager.getReligion(13)->isFromMissingMod());
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Religion kalevan_usko (kalevan_usko) comes from a mod that is missing."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 religions come from mods that are missing."));
}
