#include "CharacterManager/CharacterManager.h"
#include "CharacterManager/DynastyManager.h"
#include "CultureManager/CultureManager.h"
#include "ReligionManager/ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::CharacterManager prepCharacters()
{
	std::stringstream input;
	input << "portraits_version=2\n";
	input << "database={\n";
	input << "\t12={\n";
	input << "\t\tcountry=3\n";
	input << "\t\tscript=swe_magnus_eriksson\n";
	input << "\t\tfirst_name=name_magnus\n";
	input << "\t\tadm=16\n";
	input << "\t\tdip=5\n";
	input << "\t\tmil=26.375\n"; // fractional, it happens.
	input << "\t\tfather=4\n";
	input << "\t\tspouse={ 1601 }\n";
	input << "\t\treligion=12\n";
	input << "\t\tculture=1851\n";
	input << "\t\ttraits={ kind_hearted babbling_buffoon }\n";
	input << "\t\testate=nobles_estate\n";
	input << "\t\tdna=\"PgA7AMsABgA4AB4\"\n";
	input << "\t\tbirth_date=1316.5.1\n";
	input << "\t\tdynasty=1\n";
	input << "\t\talive_data={ fertility=70 }\n";
	input << "\t}\n";
	input << "\t13={ country=3 first_name=name_ingeborg female=yes culture=666 religion=999 dynasty=77 death_data={ death_date=1330.1.1 } }\n";
	input << "\t14=none\n";
	input << "}\n";

	EU5::CharacterManager characterManager;
	characterManager.loadCharacters(input);
	return characterManager;
}
} // namespace

TEST(EU5World_CharacterTests, primitivesDefaultToBlank)
{
	const EU5::Character character;

	EXPECT_EQ(0, character.getID());
	EXPECT_TRUE(character.getFirstName().empty());
	EXPECT_FALSE(character.getCountryID());
	EXPECT_FALSE(character.getCultureID());
	EXPECT_FALSE(character.getReligionID());
	EXPECT_FALSE(character.getDynastyID());
	EXPECT_DOUBLE_EQ(0, character.getADM());
	EXPECT_FALSE(character.isFemale());
	EXPECT_FALSE(character.isDead());
	EXPECT_TRUE(character.getTraits().empty());
}

TEST(EU5World_CharacterManagerTests, charactersCanBeLoaded)
{
	const auto characterManager = prepCharacters();

	EXPECT_EQ(2, characterManager.getCharacters().size());
	const auto& magnus = characterManager.getCharacter(12);
	ASSERT_NE(nullptr, magnus);
	EXPECT_EQ("name_magnus", magnus->getFirstName());
	EXPECT_EQ(3, *magnus->getCountryID());
	EXPECT_EQ(1851, *magnus->getCultureID());
	EXPECT_EQ(12, *magnus->getReligionID());
	EXPECT_EQ(1, *magnus->getDynastyID());
	EXPECT_EQ(date("1316.5.1"), magnus->getBirthDate());
	EXPECT_DOUBLE_EQ(16, magnus->getADM());
	EXPECT_DOUBLE_EQ(5, magnus->getDIP());
	EXPECT_DOUBLE_EQ(26.375, magnus->getMIL());
	EXPECT_THAT(magnus->getTraits(), testing::UnorderedElementsAre("kind_hearted", "babbling_buffoon"));
	EXPECT_FALSE(magnus->isFemale());
	EXPECT_FALSE(magnus->isDead());

	const auto& ingeborg = characterManager.getCharacter(13);
	EXPECT_TRUE(ingeborg->isFemale());
	EXPECT_TRUE(ingeborg->isDead());
	EXPECT_EQ(nullptr, characterManager.getCharacter(14));
}

TEST(EU5World_CharacterManagerTests, renamedCharactersKeepTheirNamesAndTheirNeighbors)
{
	// A player renamed Laleh to Gaybo. Her name comes in a block, and the characters behind her must not get lost.
	std::stringstream input;
	input << "database={\n";
	input << "\t20={\n";
	input << "\t\tcountry=1596\n";
	input << "\t\tfirst_name={\n";
	input << "\t\t\tname=\"name_laleh\"\n";
	input << "\t\t\tkey={\n";
	input << "\t\t\t\tCustom_Name=Gaybo\n";
	input << "\t\t\t}\n";
	input << "\t\t}\n";
	input << "\t\tculture=1990\n";
	input << "\t}\n";
	input << "\t21={ country=1596 first_name=\"name_walter\" culture=1055 }\n";
	input << "}\n";

	EU5::CharacterManager characterManager;
	characterManager.loadCharacters(input);

	ASSERT_EQ(2, characterManager.getCharacters().size());
	EXPECT_EQ("name_laleh", characterManager.getCharacters().at(20)->getFirstName());
	EXPECT_EQ(1990, *characterManager.getCharacters().at(20)->getCultureID());
	EXPECT_EQ("name_walter", characterManager.getCharacters().at(21)->getFirstName());
	EXPECT_EQ(1055, *characterManager.getCharacters().at(21)->getCultureID());
}

TEST(EU5World_CharacterManagerTests, culturesReligionsAndDynastiesCanBeLinked)
{
	const auto characterManager = prepCharacters();
	std::stringstream cultureInput;
	cultureInput << "database={ 1851={ name=swedish } }\n";
	EU5::CultureManager cultureManager;
	cultureManager.loadCultures(cultureInput);
	std::stringstream religionInput;
	religionInput << "database={ 12={ name=catholic } }\n";
	EU5::ReligionManager religionManager;
	religionManager.loadReligions(religionInput);
	std::stringstream dynastyInput;
	dynastyInput << "database={ 0={ key=default_dynasty name=default_dynasty } 1={ key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty home=51 } }\n";
	EU5::DynastyManager dynastyManager;
	dynastyManager.loadDynasties(dynastyInput);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	characterManager.linkCultures(cultureManager);
	characterManager.linkReligions(religionManager);
	characterManager.linkDynasties(dynastyManager);
	std::cout.rdbuf(stdOutBuf);

	const auto& magnus = characterManager.getCharacter(12);
	EXPECT_EQ("swedish", magnus->getCulture());
	EXPECT_EQ("catholic", magnus->getReligion());
	EXPECT_EQ("bjalbo_atten_dynasty", magnus->getDynastyName());

	const auto& ingeborg = characterManager.getCharacter(13);
	EXPECT_TRUE(ingeborg->getCulture().empty());
	EXPECT_TRUE(ingeborg->getDynastyName().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 characters have cultures with no definition. They'll stay cultureless."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 characters have dynasties with no definition. They're lowborn now."));
}

TEST(EU5World_DynastyManagerTests, dynastiesCanBeLoaded)
{
	std::stringstream input;
	input << "database={\n";
	input << "\t1={ key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty home=51 founder=0 head=12 countries={ 3 5 } dyn=no }\n";
	input << "\t2={ key=munso_dynasty }\n"; // nameless, key will do.
	input << "\t3=none\n";
	input << "}\n";
	EU5::DynastyManager dynastyManager;
	dynastyManager.loadDynasties(input);

	EXPECT_EQ(2, dynastyManager.getDynasties().size());
	EXPECT_EQ("bjalbo_atten_dynasty", dynastyManager.getDynasty(1)->getName());
	EXPECT_EQ("munso_dynasty", dynastyManager.getDynasty(2)->getName());
	EXPECT_EQ(nullptr, dynastyManager.getDynasty(3));
}
