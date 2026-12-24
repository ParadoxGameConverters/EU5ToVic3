#include "CharacterManager/EU5Character.h"
#include "CharacterTraitMapper/CharacterTraitMapper.h"
#include "ClayManager/ClayManager.h"
#include "CommonFunctions.h"
#include "CountryManager/EU5Country.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "Loaders/DefinesLoader/PoliticalDefinesLoader.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "Output/outCharacters/outCharacters.h"
#include "PoliticalManager/Country/Character.h"
#include "PoliticalManager/Country/Country.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
struct CharacterWorld
{
	mappers::CharacterTraitMapper traitMapper;
	V3::ClayManager clayManager;
	mappers::CultureMapper cultureMapper;
	mappers::ReligionMapper religionMapper;
	EU5::CultureLoader cultureLoader;
	EU5::ReligionLoader religionLoader;
	EU5::EU5LocalizationLoader locLoader;
};

CharacterWorld prepWorld()
{
	CharacterWorld world;
	std::stringstream traits;
	traits << "personalities = { kind_hearted = charismatic }\n";
	traits << "conditions = { sickly = sickly }\n";
	traits << "skills = { cannoneer = basic_artillery_commander }\n";
	traits << "ruler = { sum = 135 trait = basic_political_operator }\n";
	traits << "general = { sum = 135 prim = mil trait = basic_offensive_planner }\n";
	traits << "veterancy = { scarred }\n";
	traits << "incompetency = { inept }\n";
	traits << "age = { senile }\n";
	world.traitMapper.loadMappingRules(traits);

	std::stringstream english;
	english << commonItems::utf8BOM << "l_english:\n";
	english << " name_magnus: \"Magnus\"\n";
	english << " bjalbo_atten_dynasty: \"Bjalbo \"atten\"\"\n";
	world.locLoader.loadLocalizations(english);
	std::stringstream french;
	french << commonItems::utf8BOM << "l_french:\n";
	french << " name_magnus: \"Magnus le Grand\"\n";
	world.locLoader.loadLocalizations(french);
	return world;
}

V3::Character convert(CharacterWorld& world, const EU5::Character& eu5Character, const float ageShift = 0, const bool asCommander = false)
{
	return V3::Character(eu5Character,
		 world.traitMapper,
		 ageShift,
		 world.clayManager,
		 world.cultureMapper,
		 world.religionMapper,
		 world.cultureLoader,
		 world.religionLoader,
		 world.locLoader,
		 "STATE_TEST",
		 "SWE",
		 date("1337.4.1"),
		 asCommander);
}
} // namespace

TEST(V3World_CharacterTests, EU5RulerBecomesAVic3Character)
{
	auto world = prepWorld();
	std::stringstream input("first_name = name_magnus adm = 50 dip = 50 mil = 50 birth_date = 1316.5.1 traits = { kind_hearted sickly cannoneer }");
	auto eu5Character = EU5::Character(input, 12);
	eu5Character.setDynastyName("bjalbo_atten_dynasty");

	const auto character = convert(world, eu5Character);

	EXPECT_EQ("name_magnus", character.firstName);
	EXPECT_EQ("bjalbo_atten_dynasty", character.lastName);
	EXPECT_EQ("Magnus", character.localizations.at("name_magnus").at("english"));
	EXPECT_EQ("Magnus le Grand", character.localizations.at("name_magnus").at("french"));
	EXPECT_EQ("Bjalbo 'atten'", character.localizations.at("bjalbo_atten_dynasty").at("english")); // quotes would break our yml.
	EXPECT_EQ(21, character.age);
	EXPECT_EQ(date("1316.5.1"), character.birthDate);
	EXPECT_FALSE(character.female);
	EXPECT_THAT(character.traits, testing::UnorderedElementsAre("charismatic", "sickly", "basic_artillery_commander", "basic_political_operator"));
}

TEST(V3World_CharacterTests, OnlyElectedRulersLeadTheirInterestGroup)
{
	// Vic3 1.15 at start: "The ruler of Bolivia is scripted to be Celestine Dax but that character does not lead the interest group of
	// Industrialists that they belong to, which is required under Presidential Elective", "The ruler of Pisa ... leads the interest group
	// of Industrialists that they belong to, which is not allowed under Dictatorial/Hereditary", and under Parliamentary Elective the
	// ruler "should actually be" the leader of the strongest governing group.
	auto world = prepWorld();
	const V3::PoliticalDefinesLoader defines; // franchise laws and electing cultures as political_defines.txt has them
	const auto rulerFor = [&world, &defines](const std::set<std::string>& laws, const std::string& culture = "swedish") {
		std::stringstream input("first_name = name_magnus adm = 5 dip = 5 mil = 5 birth_date = 1316.5.1");
		const auto eu5Country = std::make_shared<EU5::Country>();
		eu5Country->setRuler(std::make_shared<EU5::Character>(input, 12));
		V3::Country country;
		country.setSourceCountry(eu5Country);
		V3::ProcessedData data;
		data.laws = laws;
		data.cultures = {culture};
		data.ideaEffect.rulingInterestGroups = {"ig_devout", "ig_industrialists"};
		data.ideaEffect.strongestInterestGroup = "ig_industrialists";
		country.setProcessedData(data);
		country.convertCharacters(world.traitMapper,
			 0,
			 world.clayManager,
			 world.cultureMapper,
			 world.religionMapper,
			 world.cultureLoader,
			 world.religionLoader,
			 world.locLoader,
			 date("1828.4.7"));
		country.electRuler(defines);
		return country.getProcessedData().characters.at(0);
	};

	const auto king = rulerFor({"law_monarchy", "law_census_voting"});
	EXPECT_TRUE(king.ruler);
	EXPECT_FALSE(king.igLeader);
	const auto president = rulerFor({"law_presidential_republic", "law_wealth_voting"});
	EXPECT_TRUE(president.ruler);
	EXPECT_TRUE(president.igLeader);
	EXPECT_EQ("ig_industrialists", president.interestGroup);
	const auto oligarch = rulerFor({"law_presidential_republic", "law_oligarchy"}); // no votes, a presidential oligarchy
	EXPECT_TRUE(oligarch.ruler);
	EXPECT_FALSE(oligarch.igLeader);
	const auto candidate = rulerFor({"law_parliamentary_republic", "law_landed_voting"}); // the game seats the strongest group's leader
	EXPECT_FALSE(candidate.ruler);
	EXPECT_TRUE(candidate.igLeader);
	const auto parliamentaryOligarch = rulerFor({"law_parliamentary_republic", "law_oligarchy"});
	EXPECT_TRUE(parliamentaryOligarch.ruler);
	EXPECT_FALSE(parliamentaryOligarch.igLeader);
	const auto cajun = rulerFor({"law_parliamentary_republic", "law_oligarchy"}, "cajun"); // gov_american_parliamentary elects anyway
	EXPECT_FALSE(cajun.ruler);
	EXPECT_TRUE(cajun.igLeader);
}

TEST(V3World_CharacterTests, StartingIn1836ShiftsBirthdaysToKeepAges)
{
	auto world = prepWorld();
	std::stringstream input("first_name = name_unknown_to_loc adm = 5 dip = 5 mil = 5 birth_date = 1330.1.1 female = yes");
	const auto character = convert(world, EU5::Character(input, 13), 499);

	EXPECT_EQ(7, character.age);
	EXPECT_EQ(date("1829.1.1"), character.birthDate);
	EXPECT_TRUE(character.female);
	EXPECT_EQ("Unknown To Loc", character.localizations.at("name_unknown_to_loc").at("english")); // made up from the key.
	// No skill and no traits: incompetent. And a child.
	EXPECT_THAT(character.traits, testing::UnorderedElementsAre("inept", "trait_child"));
}

TEST(V3World_CharacterTests, StartingIn1836NobodyIsBornAfterTheGameStarts)
{
	// A baby of 1337.3.1 in a 1337.4.1 save is a month old. Moved by 499 years it would be born in March 1836, after Vic3 starts;
	// it's born on the last day of 1835 instead.
	auto world = prepWorld();
	std::stringstream input("first_name = name_magnus birth_date = 1337.3.1");
	const auto character = convert(world, EU5::Character(input, 14), 499);

	EXPECT_EQ(date("1835.12.31"), character.birthDate);
}

TEST(V3World_CharacterTests, DoubleNamesAreLocalizedFromTheirParts)
{
	auto world = prepWorld();
	std::stringstream input("first_name = name_magnus.name_paul adm = 50 dip = 50 mil = 50 birth_date = 1316.5.1");
	const auto character = convert(world, EU5::Character(input, 15));

	EXPECT_EQ("name_magnus.name_paul", character.firstName);
	EXPECT_EQ("Magnus Paul", character.localizations.at("name_magnus.name_paul").at("english")); // Paul has no loc, so he's made up.
	EXPECT_EQ("Magnus le Grand Paul", character.localizations.at("name_magnus.name_paul").at("french"));
}

TEST(V3World_CharacterTests, BrokenCharactersStillGetANameAndKeysStaySafe)
{
	auto world = prepWorld();
	std::stringstream nameless("adm = 90 dip = 90 mil = 90 birth_date = 1250.1.1");
	const auto bob = convert(world, EU5::Character(nameless, 14));
	EXPECT_EQ("Bob", bob.firstName);
	EXPECT_EQ("Bob", bob.localizations.at("Bob").at("english"));
	EXPECT_THAT(bob.traits, testing::Contains("senile")); // 87 years old.

	std::stringstream weird("first_name = \"name with spaces\"");
	const auto weirdo = convert(world, EU5::Character(weird, 15));
	EXPECT_EQ("name_with_spaces", weirdo.firstName);
}

TEST(V3World_CharacterTests, GeneralsLeadWithTheirMil)
{
	auto world = prepWorld();
	std::stringstream input("first_name = name_erik adm = 30 dip = 40 mil = 85 birth_date = 1300.1.1 roles = { { type = GENERAL start = 1330.1.1 } }");
	const auto eu5Character = EU5::Character(input, 20);

	const auto general = convert(world, eu5Character, 0, true);
	EXPECT_TRUE(general.general);
	EXPECT_FALSE(general.admiral);
	EXPECT_EQ("commander_rank_4", general.commanderRank); // 85 / 20, rounded.
	// 155 skill, mostly mil. With only one trait and 80+ mil, a veteran too.
	EXPECT_THAT(general.traits, testing::UnorderedElementsAre("basic_offensive_planner", "scarred"));

	// The same fellow on the throne is a ruler, and rules like one.
	const auto ruler = convert(world, eu5Character);
	EXPECT_FALSE(ruler.general);
	EXPECT_TRUE(ruler.commanderRank.empty());
	EXPECT_THAT(ruler.traits, testing::UnorderedElementsAre("basic_political_operator"));
}

TEST(V3World_CharacterTests, CommanderRanksStayWithinWhatVic3Knows)
{
	EXPECT_EQ("commander_rank_1", V3::Character::makeCommanderRank(-3));
	EXPECT_EQ("commander_rank_3", V3::Character::makeCommanderRank(3));
	EXPECT_EQ("commander_rank_5", V3::Character::makeCommanderRank(7));
}

TEST(V3World_CharacterTests, CharactersAreWritten)
{
	V3::Character character;
	character.firstName = "name_magnus";
	character.lastName = "bjalbo_atten_dynasty";
	character.ruler = true;
	character.igLeader = true;
	character.married = true;
	character.interestGroup = "ig_landowners";
	character.culture = "swedish";
	character.religion = "catholic";
	character.birthDate = date("1815.5.1");
	character.traits = {"charismatic"};

	std::stringstream output;
	OUT::outCharacter(output, character);

	std::stringstream expected;
	expected << "\t\tcreate_character = {\n";
	expected << "\t\t\tfirst_name = name_magnus\n";
	expected << "\t\t\tlast_name = bjalbo_atten_dynasty\n";
	expected << "\t\t\truler = yes\n";
	expected << "\t\t\tig_leader = yes\n";
	expected << "\t\t\tinterest_group = ig_landowners\n";
	expected << "\t\t\tculture = cu:swedish\n";
	expected << "\t\t\treligion = rel:catholic\n";
	expected << "\t\t\tbirth_date = 1815.5.1\n";
	expected << "\t\t\ttraits = {\n\t\t\t\tcharismatic \n\t\t\t}\n";
	expected << "\t\t\ton_created = {\n\t\t\t\tset_variable = is_married\n\t\t\t}\n";
	expected << "\t\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}
