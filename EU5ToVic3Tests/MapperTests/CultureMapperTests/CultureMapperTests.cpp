#include "ClayManager/ClayManager.h"
#include "CommonFunctions.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionLoader/ReligionLoader.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

EU5::CultureLoader prepCultureLoader()
{
	const commonItems::Color::Factory colorFactory;
	EU5::CultureLoader cultureLoader;

	std::stringstream groups;
	groups
		 << "culture_group = {} additional_group = {} second_group = {} lost_group = {} named_group = {} colonial_group = {} native_group = {} cousin_group = {}";
	cultureLoader.loadCultureGroups(groups);

	std::stringstream languages;
	languages << "test_language = { family = test_family }\n";
	languages << "special_language = { dialects = { special_dialect = {} } }\n";
	languages << "named_language = {\n";
	languages << "	male_names = { name_john name_john.name_george \"Jean-Baptiste\" name_unlocalized }\n";
	languages << "	female_names = { name_mary }\n";
	languages << "	dynasty_names = { name_dynasty }\n";
	languages << "	lowborn = { muller Kant }\n";
	languages << "	dialects = { named_dialect = { female_names = { name_anne name_bertha name_chun } } }\n";
	languages << "}\n";
	cultureLoader.loadLanguages(languages, colorFactory);

	std::stringstream cultures;
	cultures << "culture1 = { language = test_language culture_groups = { culture_group } }\n";
	cultures << "culture2 = { language = test_language culture_groups = { culture_group } }\n";
	cultures << "culture3 = { language = test_language culture_groups = { culture_group } }\n";
	cultures << "culture4 = { language = test_language culture_groups = { culture_group } }\n";
	cultures << "culture5 = { language = test_language color = rgb { 112 254 237 } culture_groups = { culture_group } }\n";
	cultures << "culture6 = { language = test_language culture_groups = { additional_group } }\n";
	cultures << "culture7 = { language = test_language culture_groups = { additional_group } }\n";
	cultures << "culture8 = { language = test_language culture_groups = { additional_group } }\n";
	cultures << "unmapped_culture = { culture_groups = { lost_group } }\n";
	cultures << "multigroup_culture = { language = test_language culture_groups = { additional_group second_group } }\n";
	cultures << "twogroup_culture = { language = test_language culture_groups = { lost_group named_group } }\n";
	cultures << "dialect_culture = { language = special_dialect culture_groups = { lost_group } }\n";
	cultures << "language_culture = { language = special_language culture_groups = { lost_group } }\n";
	cultures << "named_culture = { language = named_dialect color = rgb { 1 2 3 } culture_groups = { named_group } }\n";
	cultures << "colonist = { language = test_language tags = { european_gfx } culture_groups = { colonial_group } }\n";
	cultures << "settler = { language = test_language tags = { european_gfx } culture_groups = { colonial_group } }\n";
	cultures << "pioneer = { language = test_language culture_groups = { colonial_group } }\n";
	cultures << "native = { language = test_language tags = { american_gfx } culture_groups = { native_group } }\n";
	cultures << "cousin = { language = test_language culture_groups = { cousin_group native_group } }\n";
	cultureLoader.loadCultures(cultures, colorFactory);

	return cultureLoader;
}

EU5::ReligionLoader prepReligionLoader()
{
	const commonItems::Color::Factory colorFactory;
	EU5::ReligionLoader religionLoader;
	std::stringstream groups;
	groups << "vanilla_group_1 = {} mod_group_1 = {} mod_group_2 = {}";
	religionLoader.loadReligionGroups(groups, colorFactory);
	std::stringstream religions;
	religions << "religion_1 = { group = vanilla_group_1 } religion_2 = { group = mod_group_1 } religion_3 = { group = mod_group_2 }";
	religionLoader.loadReligions(religions, colorFactory);
	return religionLoader;
}

EU5::EU5LocalizationLoader prepLocs()
{
	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " unmapped_culture: \"Unmapped\"\n";
	input << " culture5: \"Culture 5\"\n";
	input << " named_culture: \"Named\"\n";
	input << " colonist: \"Colonist\"\n";
	input << " colonial_group: \"Colonial\"\n";
	input << " named_group: \"Named Folk\"\n";
	input << " name_john:\"John\"\n";
	input << " name_john.named_language: \"Johann\"\n";
	input << " name_george: \"George\"\n";
	input << " name_mary: \"Mary\"\n";
	input << " name_anne: \"Anne\"\n";
	input << " name_anne.named_dialect: \"Anja\"\n";
	input << " name_berta: \"Berta\"\n";
	input << " name_bertha.named_dialect: \"$name_berta$\"\n"; // pointing elsewhere
	input << " name_chun: \"Chṳ̂n\"\n";
	input << " name_dynasty: \"von Dynasty\"\n";
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);
	return locs;
}

std::tuple<mappers::CultureMapper, V3::ClayManager, EU5::CultureLoader, EU5::ReligionLoader> prepMappers()
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	mappers::CultureMapper culMapper;
	culMapper.loadMappingRules("TestFiles/configurables/culture_map.txt");
	culMapper.loadColonialRules("TestFiles/configurables/colonial_regions.txt");
	culMapper.loadWesternizationRules("TestFiles/configurables/westernization.txt");
	return std::tuple{culMapper, clayManager, prepCultureLoader(), prepReligionLoader()};
}

// Natives live in STATE_TEST_1 (test_1_strategic_regions), colonists come from STATE_TEST_4 (test_2_strategic_regions).
void catalogueNatives(mappers::CultureMapper& culMapper,
	 const V3::ClayManager& clayManager,
	 EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader)
{
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	std::stringstream templates;
	templates << "home_of_natives = { topography = flatland culture = native }\n";
	templates << "home_of_colonists = { topography = flatland religion = religion_1 culture = colonist }\n";
	templates << "empty_lake = { topography = lakes }\n";
	cultureLoader.loadNativeCultures(templates);

	std::stringstream mappings;
	mappings << "0.0.0 = {\n";
	mappings << "	link = { eu5 = home_of_natives vic3 = x112233 }\n";
	mappings << "	link = { eu5 = home_of_colonists vic3 = x345678 }\n";
	mappings << "}\n";
	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings(mappings);

	culMapper.catalogueNativeCultures(cultureLoader, provinceMapper, clayManager);
}

void generateDefinitions(mappers::CultureMapper& culMapper,
	 const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader)
{
	culMapper.loadCultureDefinitions(modFS);
	culMapper.generateCultureDefinitions("TestFiles/configurables/name_lists.txt",
		 "TestFiles/configurables/name_list_map.txt",
		 "TestFiles/configurables/culture_trait_heritage_map.txt",
		 "TestFiles/configurables/culture_trait_language_map.txt",
		 "TestFiles/configurables/culture_trait_tradition_map.txt",
		 clayManager,
		 cultureLoader,
		 religionLoader,
		 prepLocs());
}
} // namespace

TEST(Mappers_CultureMapperTests, noMatchesMatchesRequestRecordsAndWarnsOnce)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto& match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "nonsense", "", "SOMESTATE", "");
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Culture nonsense in state SOMESTATE matches nothing. It passes through under its own name.)"));
	EXPECT_EQ("nonsense", *match);
	EXPECT_TRUE(culMapper.getUnMappedCultures().contains("nonsense"));
}

TEST(Mappers_CultureMapperTests, simpleMatchMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "somereligion", "SOMESTATE", "TAG");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMapperTests, simpleMatchMatchesBetweenMultipleCultures)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture3", "somereligion", "SOMESTATE", "TAG");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture2", *match);
}

TEST(Mappers_CultureMapperTests, religionOwnerMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture4", "religion_2", "SOMESTATE", "TAG");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture4", *match);
}

TEST(Mappers_CultureMapperTests, religionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture4", "religion_2", "SOMESTATE", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture5", *match);
}

TEST(Mappers_CultureMapperTests, cultureFallbackMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture4", "religion_3", "SOMESTATE", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture6", *match);
}

TEST(Mappers_CultureMapperTests, superRegionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture5", "somereligion", "STATE_TEST_4", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture7", *match);
}

TEST(Mappers_CultureMapperTests, regionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture5", "somereligion", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture8", *match);
}

TEST(Mappers_CultureMapperTests, stateMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture5", "somereligion", "STATE_TEST_1", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture9", *match);
}

TEST(Mappers_CultureMapperTests, regionReligionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture5", "religion_2", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture10", *match); // religion_2 is in mod_group_1
}

TEST(Mappers_CultureMapperTests, regionNonReligionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture5", "religion_1", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture11", *match);
}

TEST(Mappers_CultureMapperTests, cultureGroupRegionReligionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture6", "religion_2", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture12", *match);
}

TEST(Mappers_CultureMapperTests, cultureGroupReligionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture6", "religion_2", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture13", *match);
}

TEST(Mappers_CultureMapperTests, cultureGroupRegionMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture6", "religion_1", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture14", *match);
}

TEST(Mappers_CultureMapperTests, cultureGroupMatches)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture6", "religion_1", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("culture6", *match); // this passes through as there's no direct cultural group mapping for culture6.
}

TEST(Mappers_CultureMapperTests, macrosAreLoaded1)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture8", "religion_1", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture16", *match);
	EXPECT_EQ("eu5 = culture8", culMapper.getMacros().at("@cultural_macro"));
}

TEST(Mappers_CultureMapperTests, macrosAreLoaded2)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture8", "religion_1", "STATE_TEST_1", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture17", *match);
}

TEST(Mappers_CultureMapperTests, missingMacrosAreIgnoredAndTheRuleLivesOn)
{
	mappers::CultureMapper culMapper;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	culMapper.loadMappingRules("TestFiles/configurables/culture_map.txt");
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Culture mapping rule for vculture22 requests unknown macro @missing_macro. Ignoring the macro.)"));

	V3::ClayManager clayManager;
	const auto cultureLoader = prepCultureLoader();
	const auto religionLoader = prepReligionLoader();
	EXPECT_EQ("vculture22", *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "culture9", "", "", ""));
}

TEST(Mappers_CultureMapperTests, multiGroupCultureMatchesOnAnyOfItsGroups)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	// multigroup_culture is in additional_group and second_group. Additional_group rules are all regional or religious, and don't fire here.
	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "multigroup_culture", "religion_1", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture20", *match);

	// But they still fire where they should, as additional_group is the culture's group just as well.
	match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "multigroup_culture", "religion_1", "STATE_TEST_2", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture14", *match);
}

TEST(Mappers_CultureMapperTests, dialectRulesMatchDialectSpeakers)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "dialect_culture", "", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture18", *match);
}

TEST(Mappers_CultureMapperTests, languageRulesMatchLanguageSpeakers)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "language_culture", "", "STATE_TEST_3", "GAT");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture19", *match);
}

TEST(Mappers_CultureMapperTests, rulesCanBeExpandedWithUnmappedCultures)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	EXPECT_FALSE(culMapper.getUnMappedCultures().contains("unmapped_culture"));

	// now expand
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	EXPECT_TRUE(culMapper.getUnMappedCultures().contains("unmapped_culture"));
	EXPECT_TRUE(culMapper.getUnMappedCultures().contains("culture5")); // only regional rules for culture5.
	EXPECT_FALSE(culMapper.getUnMappedCultures().contains("culture1"));

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "unmapped_culture", "", "SOMESTATE", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("unmapped_culture", *match);
}

TEST(Mappers_CultureMapperTests, onlyNewcomersInColoniesAreNeoCultureCandidates)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	catalogueNatives(culMapper, clayManager, cultureLoader, religionLoader);

	EXPECT_TRUE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "colonist", "STATE_TEST_1"));		  // far from home in usa_north_colony
	EXPECT_TRUE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "named_culture", "STATE_TEST_1")); // nobody's native, any looks
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "native", "STATE_TEST_1"));		  // at home in usa_north_colony
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "cousin", "STATE_TEST_1"));		  // nowhere at start, but natives' kin
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "colonist", "STATE_TEST_4"));	  // at home, colony or not
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "pioneer", "STATE_TEST_4"));		  // colonist's kin is at home too
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "colonist", "STATE_NOWHERE"));	  // no colony
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "colonist", ""));
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "nonsense", "STATE_TEST_1")); // unknown culture
}

TEST(Mappers_CultureMapperTests, withoutKnownNativesNobodyIsANeoCultureCandidate)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "colonist", "STATE_TEST_1"));
}

TEST(Mappers_CultureMapperTests, nativeCulturesAreReadFromLocationTemplates)
{
	EU5::CultureLoader cultureLoader;
	std::stringstream templates;
	templates << "stockholm = { topography = flatland vegetation = grasslands religion = catholic culture = swedish raw_material = clay }\n";
	templates << "lake_vattern = { topography = lakes }\n";
	cultureLoader.loadNativeCultures(templates);

	EXPECT_THAT(cultureLoader.getLocationNativeCultures(), testing::UnorderedElementsAre(std::pair<const std::string, std::string>{"stockholm", "swedish"}));
}

TEST(Mappers_CultureMapperTests, closestCultureGroupIsTheSmallestOne)
{
	const auto cultureLoader = prepCultureLoader();

	EXPECT_EQ("named_group", cultureLoader.getClosestCultureGroup("twogroup_culture")); // 2 members beat lost_group's 4
	EXPECT_EQ("colonial_group", cultureLoader.getClosestCultureGroup("colonist"));
	EXPECT_EQ("nonsense", cultureLoader.getClosestCultureGroup("nonsense")); // unknown cultures are their own group
}

TEST(Mappers_CultureMapperTests, neoCulturesAreGeneratedForColonistsWithoutRegionalRules)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_1", "GAT", true);
	ASSERT_TRUE(match);
	EXPECT_EQ("neo-usa_north_colony-colonial_group", *match);

	// Asking again gets the same neoculture, and suspicious matches know about it too.
	EXPECT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_2", "GAT", true));
	EXPECT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.suspiciousCultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_1", "GAT"));

	// Pioneers are colonists' kin, so they join the same people.
	EXPECT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.suspiciousCultureMatch(clayManager, cultureLoader, religionLoader, "pioneer", "", "STATE_TEST_1", "GAT"));
	EXPECT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "pioneer", "", "STATE_TEST_1", "GAT", true));

	// At home, colonists are colonists.
	EXPECT_EQ("vculture24", *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_NOWHERE", "GAT"));
}

TEST(Mappers_CultureMapperTests, regionalRulesBeatNeoCultures)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_4", "GAT", true);
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture23", *match);
}

TEST(Mappers_CultureMapperTests, neoCultureOverridesMatchWithoutRegions)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();

	EXPECT_TRUE(culMapper.isCultureNeoCulturallyOverridden("settler"));
	auto match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "settler", "", "STATE_TEST_1", "GAT", true);
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture21", *match);
}

TEST(Mappers_CultureMapperTests, cultureDefsCanBeGenerated)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	EXPECT_TRUE(culMapper.getV3CultureDefinitions().empty());

	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);

	// Vanilla defs are kept as they are.
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("vculture1"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("vculture2"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("vculture3"));

	// Unmapped EU5 cultures get generated ones. Mapped ones don't, and rule targets that don't exist anywhere get nothing either.
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("culture5"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("culture6"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("unmapped_culture"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("named_culture"));
	EXPECT_TRUE(culMapper.getV3CultureDefinitions().contains("twogroup_culture"));
	EXPECT_FALSE(culMapper.getV3CultureDefinitions().contains("culture1"));
	EXPECT_FALSE(culMapper.getV3CultureDefinitions().contains("dialect_culture"));
	EXPECT_FALSE(culMapper.getV3CultureDefinitions().contains("vculture16"));

	// culture5 maps via:
	// link = { eu5group = culture_group heritage = testtrait2 ethnicity = testable2 graphics = gr2 obsession = tea obsession = wine }
	// link = { eu5group = culture_group name_pool = name_list_test2 }
	const auto& def1 = culMapper.getV3CultureDefinitions().at("culture5");
	EXPECT_EQ("culture5", def1.name);
	ASSERT_TRUE(def1.color);
	EXPECT_EQ("= rgb { 112 254 237 }", (*def1.color).outputRgb()); // from EU5
	EXPECT_EQ("testtrait2", def1.heritage);
	EXPECT_EQ("test_lang8", def1.language); // test_language beats culture_group
	EXPECT_THAT(def1.traditions, testing::UnorderedElementsAre("test_trad1", "test_trad2"));
	EXPECT_THAT(def1.obsessions, testing::UnorderedElementsAre("tea", "wine"));
	EXPECT_THAT(def1.maleCommonFirstNames, testing::UnorderedElementsAre("male3", "male4"));
	EXPECT_THAT(def1.femaleCommonFirstNames, testing::UnorderedElementsAre("female3", "female4"));
	EXPECT_THAT(def1.nobleLastNames, testing::UnorderedElementsAre("dyn3", "dyn4"));
	EXPECT_THAT(def1.commonLastNames, testing::UnorderedElementsAre("dyn3", "dyn4"));
	EXPECT_THAT(def1.maleRegalFirstNames, testing::UnorderedElementsAre("male3", "male4"));
	EXPECT_THAT(def1.femaleRegalFirstNames, testing::UnorderedElementsAre("female3", "female4"));
	EXPECT_TRUE(def1.regalLastNames.empty()); // we don't map these atm.
	EXPECT_THAT(def1.ethnicities, testing::UnorderedElementsAre("testable2"));
	EXPECT_EQ("gr2", def1.graphics);
	EXPECT_EQ("Culture 5", def1.locBlock.at("english"));
	EXPECT_EQ(10, culMapper.getWesternizationScoreForCulture("culture5"));
	EXPECT_EQ(5, culMapper.getIndustryScoreForCulture("culture5"));

	// unmapped_culture has no mapping links whatsoever, no language, and is scraping defaults
	const auto& def2 = culMapper.getV3CultureDefinitions().at("unmapped_culture");
	EXPECT_EQ("unmapped_culture", def2.name);
	ASSERT_TRUE(def2.color);
	EXPECT_EQ("= rgb { 91 251 103 }", (*def2.color).outputRgb()); // generated from the name
	EXPECT_FALSE(def2.heritage);
	EXPECT_FALSE(def2.language);
	EXPECT_TRUE(def2.maleCommonFirstNames.empty());
	EXPECT_TRUE(def2.femaleCommonFirstNames.empty());
	EXPECT_TRUE(def2.nobleLastNames.empty());
	EXPECT_TRUE(def2.commonLastNames.empty());
	EXPECT_THAT(def2.ethnicities, testing::UnorderedElementsAre("neutral")); // fallback default
	EXPECT_EQ("generic", def2.graphics);												 // generic fallback for everyone.
	EXPECT_EQ("Unmapped", def2.locBlock.at("english"));
	EXPECT_EQ(0, culMapper.getWesternizationScoreForCulture("unmapped_culture"));
}

TEST(Mappers_CultureMapperTests, generatedCulturesTakeNamesFromTheirEU5LanguageAndDialect)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);

	// named_culture speaks named_dialect of named_language. Nothing in name_list_map.txt for it, so EU5 names it is.
	const auto& def = culMapper.getV3CultureDefinitions().at("named_culture");
	EXPECT_EQ("testtrait7", def.heritage); // from named_group
	EXPECT_EQ("test_lang7", def.language); // from named_language, through the dialect
	EXPECT_TRUE(def.traditions.empty());	// nothing mapped
	EXPECT_EQ("= rgb { 1 2 3 }", (*def.color).outputRgb());

	// Male names come from the language: localized for the language where it bothers, glued together where they're compound,
	// raw where they're raw, and dropped where nobody localized them.
	EXPECT_THAT(def.maleCommonFirstNames, testing::UnorderedElementsAre("eu5_Johann", "eu5_Johann_George", "eu5_Jean-Baptiste"));
	EXPECT_THAT(def.maleRegalFirstNames, testing::UnorderedElementsAre("eu5_Johann", "eu5_Johann_George", "eu5_Jean-Baptiste"));
	// Female names come from the dialect, which has its own. One points to another name, and one has letters no loc key can carry.
	// How such letters normalize depends on the platform (Ch0_n on Windows, Ch__n on Linux), so we look the key up by its text.
	const auto chun = std::ranges::find_if(def.nameLocBlock, [](const auto& entry) {
		return entry.second == "Chṳ̂n";
	});
	ASSERT_NE(def.nameLocBlock.end(), chun);
	EXPECT_TRUE(chun->first.starts_with("eu5_Ch") && chun->first.ends_with("_n"));
	EXPECT_THAT(def.femaleCommonFirstNames, testing::UnorderedElementsAre("eu5_Anja", "eu5_Berta", chun->first));
	EXPECT_EQ("Berta", def.nameLocBlock.at("eu5_Berta"));
	// Dynasties for nobles, lowborn names for commoners.
	EXPECT_THAT(def.nobleLastNames, testing::UnorderedElementsAre("eu5_von_Dynasty"));
	EXPECT_THAT(def.commonLastNames, testing::UnorderedElementsAre("eu5_Muller", "eu5_Kant"));

	EXPECT_EQ("Johann George", def.nameLocBlock.at("eu5_Johann_George"));
	EXPECT_EQ("Muller", def.nameLocBlock.at("eu5_Muller"));
	EXPECT_EQ("Named", def.locBlock.at("english"));
}

TEST(Mappers_CultureMapperTests, nameKeysLeaveTheGamesTextsAlone)
{
	// Should a game text share eu5_Berta's hash, Berta goes by eu5_Berta_ and keeps her text.
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	const auto registry = std::make_shared<helpers::LocKeyRegistry>();
	registry->addKey("eu5_Berta");
	culMapper.setLocKeyRegistry(registry);
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);

	const auto& def = culMapper.getV3CultureDefinitions().at("named_culture");
	EXPECT_FALSE(def.femaleCommonFirstNames.contains("eu5_Berta"));
	EXPECT_TRUE(def.femaleCommonFirstNames.contains("eu5_Berta_"));
	EXPECT_FALSE(def.nameLocBlock.contains("eu5_Berta"));
	EXPECT_EQ("Berta", def.nameLocBlock.at("eu5_Berta_"));
	EXPECT_TRUE(def.femaleCommonFirstNames.contains("eu5_Anja")); // the rest keep theirs
}

TEST(Mappers_CultureMapperTests, generatedCulturesFallThroughTheirGroupsInOrder)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
	std::cout.rdbuf(cout_buffer);

	// twogroup_culture is in lost_group (unmapped) and named_group. Second group catches it.
	const auto& def = culMapper.getV3CultureDefinitions().at("twogroup_culture");
	EXPECT_EQ("testtrait7", def.heritage);
	EXPECT_EQ("test_lang8", def.language); // from test_language

	// test_language has no names, and nobody gave twogroup_culture a pool.
	EXPECT_TRUE(def.maleCommonFirstNames.empty());
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     EU5 culture twogroup_culture has no names in EU5 (language: test_language))"));
	// unmapped_culture has nothing at all.
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     EU5 culture unmapped_culture (language: ) has no mapped traits.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 3 EU5 cultures have no traits in the culture_trait maps."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 5 EU5 cultures have no names, in EU5 or in name_list_map.txt. Their people are nameless."));
}

TEST(Mappers_CultureMapperTests, neoCulturesGetGeneratedDefinitions)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	const auto& match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_1", "GAT", true);
	ASSERT_EQ("neo-usa_north_colony-colonial_group", *match);
	// Pioneers join colonists, which leaves the colony with one people.
	ASSERT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "pioneer", "", "STATE_TEST_1", "GAT", true));

	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);

	ASSERT_TRUE(culMapper.getV3CultureDefinitions().contains("neo-usa_north_colony-colonial_group"));
	const auto& def = culMapper.getV3CultureDefinitions().at("neo-usa_north_colony-colonial_group");
	EXPECT_EQ("neo-usa_north_colony-colonial_group", def.name);
	EXPECT_EQ("testtrait8", def.heritage);						// from colonial_group, same as the parent
	EXPECT_EQ("Appalachian", def.locBlock.at("english")); // alone in the colony
	ASSERT_TRUE(def.color);
	EXPECT_EQ("= rgb { 244 228 191 }", (*def.color).outputRgb()); // from its own name, not the parent's
}

TEST(Mappers_CultureMapperTests, culturesWithoutLastNamesBorrowThemFromRelatedGameCultures)
{
	// pioneer and islander have no last names in EU5. Only pioneers have kin in the game.
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	const commonItems::Color::Factory colorFactory;
	std::stringstream language;
	language << "island_language = { male_names = { name_john } female_names = { name_berta } }";
	cultureLoader.loadLanguages(language, colorFactory);
	std::stringstream culture;
	culture << "islander = { language = island_language culture_groups = { lost_group } }";
	cultureLoader.loadCultures(culture, colorFactory);
	std::stringstream rule;
	rule << "link = { vic3 = vculture2 eu5 = pioneer eu5religion = religion_1 }\n"; // only some pioneers, so not kin.
	rule << "link = { vic3 = vculture1 eu5 = pioneer }\n";
	culMapper.loadMappingRules(rule);
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	ASSERT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "pioneer", "", "STATE_TEST_1", "GAT", true));
	ASSERT_EQ("neo-usa_north_colony-named_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "named_culture", "", "STATE_TEST_1", "GAT", true));

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
	std::cout.rdbuf(cout_buffer);

	const auto& pioneers = culMapper.getV3CultureDefinitions().at("neo-usa_north_colony-colonial_group");
	EXPECT_THAT(pioneers.commonLastNames, testing::UnorderedElementsAre("cln1", "cln2"));
	EXPECT_THAT(pioneers.nobleLastNames, testing::UnorderedElementsAre("nln1", "nln2"));
	EXPECT_TRUE(pioneers.maleCommonFirstNames.empty()); // last names are all we borrow
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[DEBUG]     Culture neo-usa_north_colony-colonial_group has no last names in EU5. Borrowing them from vculture1."));

	// Those with last names of their own keep them.
	const auto& namedFolk = culMapper.getV3CultureDefinitions().at("neo-usa_north_colony-named_group");
	EXPECT_THAT(namedFolk.commonLastNames, testing::UnorderedElementsAre("eu5_Muller", "eu5_Kant"));

	// And those without kin use their first names again.
	const auto& islanders = culMapper.getV3CultureDefinitions().at("islander");
	EXPECT_THAT(islanders.commonLastNames, testing::UnorderedElementsAre("eu5_John"));
	EXPECT_THAT(islanders.nobleLastNames, testing::UnorderedElementsAre("eu5_John"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     Culture islander has no last names in EU5, and no related Vic3 culture to borrow them from."));
	EXPECT_THAT(log.str(), testing::HasSubstr("cultures have no last names, in EU5 or in a related Vic3 culture. First names stand in for them."));
}

TEST(Mappers_CultureMapperTests, neoCulturesSharingAColonyAreNamedAfterTheirGroups)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	ASSERT_EQ("neo-usa_north_colony-colonial_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "colonist", "", "STATE_TEST_1", "GAT", true));
	ASSERT_EQ("neo-usa_north_colony-named_group",
		 *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "named_culture", "", "STATE_TEST_1", "GAT", true));

	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);

	const auto& colonials = culMapper.getV3CultureDefinitions().at("neo-usa_north_colony-colonial_group");
	EXPECT_EQ("Colonial-American", colonials.locBlock.at("english"));
	const auto& namedFolk = culMapper.getV3CultureDefinitions().at("neo-usa_north_colony-named_group");
	EXPECT_EQ("Named Folk-American", namedFolk.locBlock.at("english"));
	EXPECT_TRUE(namedFolk.maleCommonFirstNames.contains("eu5_Johann")); // names still come from named_culture, the first one in
}

TEST(Mappers_CultureMapperTests, neoCulturesTakeAfterTheirMostNumerousPeople)
{
	// twogroup_culture comes first, and has no names. named_culture has them.
	const std::string neoCulture = "neo-usa_north_colony-named_group";
	const auto isNamed = [&neoCulture](const double twogroupSize, const double namedSize) {
		auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
		culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
		for (const auto& culture: {"twogroup_culture", "named_culture"})
			EXPECT_EQ(neoCulture, *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, culture, "", "STATE_TEST_1", "GAT", true));
		culMapper.countNeoCulturePeople("twogroup_culture", neoCulture, twogroupSize);
		culMapper.countNeoCulturePeople("named_culture", neoCulture, namedSize / 2); // they live in two places.
		culMapper.countNeoCulturePeople("named_culture", neoCulture, namedSize / 2);
		culMapper.countNeoCulturePeople("named_culture", "vculture1", 1000); // these didn't join.
		generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
		return culMapper.getV3CultureDefinitions().at(neoCulture).maleCommonFirstNames.contains("eu5_Johann");
	};

	EXPECT_TRUE(isNamed(3, 4));
	EXPECT_FALSE(isNamed(4, 3));
	EXPECT_FALSE(isNamed(3, 3)); // on a tie the first one in stays.
	EXPECT_FALSE(isNamed(0, 0));
}

TEST(Mappers_CultureMapperTests, unknownCulturesGetNoDefinitions)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	const auto& match = culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "garbage_culture", "", "STATE_TEST_1", "GAT");
	ASSERT_EQ("garbage_culture", *match); // passes through, but

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
	std::cout.rdbuf(cout_buffer);

	// there's nothing to build it from.
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     EU5 cultures don't contain garbage_culture. It gets no definition.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 8 cultures in use are unknown to EU5 and get no definition."));
	EXPECT_FALSE(culMapper.getV3CultureDefinitions().contains("garbage_culture"));
}

TEST(Mappers_CultureMapperTests, culturesWithHeritageButNoLanguageSpeakGreek)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	// colonial_group maps to a heritage, but to no language.
	const commonItems::Color::Factory colorFactory;
	std::stringstream cultures("speechless = { culture_groups = { colonial_group } }");
	cultureLoader.loadCultures(cultures, colorFactory);
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	ASSERT_EQ("speechless", *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "speechless", "", "STATE_TEST_1", "GAT"));

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
	std::cout.rdbuf(cout_buffer);

	const auto& def = culMapper.getV3CultureDefinitions().at("speechless");
	EXPECT_EQ("testtrait8", def.heritage);
	EXPECT_EQ("language_greek", def.language);
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[DEBUG]     EU5 culture speechless (language: ) has no language in culture_trait_language_map.txt. Speaking Greek."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 EU5 cultures have no language in culture_trait_language_map.txt. They speak Greek."));
}

TEST(Mappers_CultureMapperTests, cultureMapperCanCompareCulturalTraits)
{
	mappers::CultureMapper culMapper;
	culMapper.loadCultureDefinitions(modFS);
	culMapper.loadTraitDefinitions(modFS);

	ASSERT_TRUE(culMapper.doCulturesShareHeritage("vculture1", "vculture2"));
	EXPECT_FALSE(*culMapper.doCulturesShareHeritage("vculture1", "vculture2"));
	EXPECT_TRUE(*culMapper.doCulturesShareHeritage("vculture1", "vculture3"));
	ASSERT_TRUE(culMapper.doCulturesShareLanguage("vculture1", "vculture2"));
	EXPECT_FALSE(*culMapper.doCulturesShareLanguage("vculture1", "vculture2"));
	EXPECT_TRUE(*culMapper.doCulturesShareLanguage("vculture1", "vculture3"));
	ASSERT_TRUE(culMapper.doCulturesShareTradition("vculture1", "vculture2"));
	EXPECT_TRUE(*culMapper.doCulturesShareTradition("vculture1", "vculture2"));  // tradition_trait_1
	EXPECT_FALSE(*culMapper.doCulturesShareTradition("vculture1", "vculture3")); // 1 vs 2
}

TEST(Mappers_CultureMapperTests, cultureMapperDoesNotCompareBrokenCulturalTraits)
{
	mappers::CultureMapper culMapper;
	culMapper.loadCultureDefinitions(modFS);
	culMapper.loadTraitDefinitions(modFS);

	EXPECT_EQ(std::nullopt, culMapper.doCulturesShareHeritage("vculture1", "nonsense"));
	EXPECT_EQ(std::nullopt, culMapper.doCulturesShareLanguage("nonsense", "vculture1"));
	EXPECT_EQ(std::nullopt, culMapper.doCulturesShareTradition("vculture1", "nonsense"));
}

TEST(Mappers_CultureMapperTests, emptyMapperPassesEverythingThrough)
{
	mappers::CultureMapper culMapper;
	std::stringstream input;
	culMapper.loadMappingRules(input);
	V3::ClayManager clayManager;
	EU5::CultureLoader cultureLoader;
	EU5::ReligionLoader religionLoader;

	EXPECT_EQ("whatever", *culMapper.cultureMatch(clayManager, cultureLoader, religionLoader, "whatever", "", "", "", false, true));
	EXPECT_FALSE(culMapper.isNeoCultureCandidate(clayManager, cultureLoader, "whatever", "STATE_TEST_1"));
}

TEST(Mappers_CultureMapperTests, brokenNamePoolsFallBackToEU5Names)
{
	auto [culMapper, clayManager, cultureLoader, religionLoader] = prepMappers();
	const commonItems::Color::Factory colorFactory;
	// name_list_map.txt gives pooled_language a pool name_lists.txt doesn't have.
	std::stringstream languages("pooled_language = { male_names = { Hans } }");
	cultureLoader.loadLanguages(languages, colorFactory);
	std::stringstream cultures("pooled_culture = { language = pooled_language }");
	cultureLoader.loadCultures(cultures, colorFactory);
	culMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	generateDefinitions(culMapper, clayManager, cultureLoader, religionLoader);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr("EU5 culture pooled_culture has a namepool name_list_missing which doesn't exist. Falling back to EU5 names."));
	EXPECT_THAT(culMapper.getV3CultureDefinitions().at("pooled_culture").maleCommonFirstNames, testing::UnorderedElementsAre("eu5_Hans"));
}
