#include "ClayManager/ClayManager.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMappingRule.h"
#include "ReligionLoader/ReligionLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

EU5::CultureLoader loadCultures(const std::string& cultures, const std::string& languages = {})
{
	const commonItems::Color::Factory colorFactory;
	EU5::CultureLoader cultureLoader;
	std::stringstream languageStream(languages);
	cultureLoader.loadLanguages(languageStream, colorFactory);
	std::stringstream cultureStream(cultures);
	cultureLoader.loadCultures(cultureStream, colorFactory);
	return cultureLoader;
}

EU5::ReligionLoader loadReligions(const std::string& religions)
{
	const commonItems::Color::Factory colorFactory;
	EU5::ReligionLoader religionLoader;
	std::stringstream religionStream(religions);
	religionLoader.loadReligions(religionStream, colorFactory);
	return religionLoader;
}

V3::ClayManager loadClay()
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();
	return clayManager;
}
} // namespace

TEST(Mappers_CultureMappingRuleTests, primitivesDefaultsToBlank)
{
	const mappers::CultureMappingRule mapping;

	EXPECT_TRUE(mapping.getRequestedMacros().empty());
	EXPECT_TRUE(mapping.getCultures().empty());
	EXPECT_TRUE(mapping.getCultureGroups().empty());
	EXPECT_TRUE(mapping.getLanguages().empty());
	EXPECT_TRUE(mapping.getDialects().empty());
	EXPECT_TRUE(mapping.getReligions().empty());
	EXPECT_TRUE(mapping.getReligionGroups().empty());
	EXPECT_TRUE(mapping.getRegions().empty());
	EXPECT_TRUE(mapping.getOwners().empty());
	EXPECT_TRUE(mapping.getV3Culture().empty());
	EXPECT_FALSE(mapping.getNeoCultureOverride());
}

TEST(Mappers_CultureMappingRuleTests, primitivesCanBeLoaded)
{
	std::stringstream input;
	input << "vic3 = vic3Culture eu5 = culture1 eu5 = culture2 eu5group = cgroup1 eu5group = cgroup2";
	input << " eu5language = lang1 eu5language = lang2 eu5dialect = dialect1 eu5dialect = dialect2";
	input << " eu5religion = religion1 eu5religion = religion2 eu5religiongroup = rgroup1 eu5religiongroup = rgroup2";
	input << " @macro1 @macro2 @macro3 ";
	input << " region = region1 region = region2 owner = TAG1 owner = TAG2 neoculture_override = yes }";

	mappers::CultureMappingRule mapping;
	mapping.loadMappingRules(input);

	EXPECT_EQ("vic3Culture", mapping.getV3Culture());
	EXPECT_THAT(mapping.getCultures(), testing::UnorderedElementsAre("culture1", "culture2"));
	EXPECT_THAT(mapping.getCultureGroups(), testing::UnorderedElementsAre("cgroup1", "cgroup2"));
	EXPECT_THAT(mapping.getLanguages(), testing::UnorderedElementsAre("lang1", "lang2"));
	EXPECT_THAT(mapping.getDialects(), testing::UnorderedElementsAre("dialect1", "dialect2"));
	EXPECT_THAT(mapping.getReligions(), testing::UnorderedElementsAre("religion1", "religion2"));
	EXPECT_THAT(mapping.getReligionGroups(), testing::UnorderedElementsAre("rgroup1", "rgroup2"));
	EXPECT_THAT(mapping.getRegions(), testing::UnorderedElementsAre("region1", "region2"));
	EXPECT_THAT(mapping.getOwners(), testing::UnorderedElementsAre("TAG1", "TAG2"));
	EXPECT_THAT(mapping.getRequestedMacros(), testing::UnorderedElementsAre("@macro1", "@macro2", "@macro3"));
	EXPECT_TRUE(mapping.getNeoCultureOverride());
}

TEST(Mappers_CultureMappingRuleTests, eu4KeysAreNotUnderstood)
{
	mappers::CultureMappingRule mapping;
	mapping.loadMappingRules("vic3 = vculture1 eu4 = culture1 eu4group = cgroup1 religion = religion1 religion_group = rgroup1");

	EXPECT_TRUE(mapping.getCultures().empty());
	EXPECT_TRUE(mapping.getCultureGroups().empty());
	EXPECT_TRUE(mapping.getReligions().empty());
	EXPECT_TRUE(mapping.getReligionGroups().empty());
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnSimpleCulture)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1");

	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnSimpleCultureFailsForWrongCulture)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture2", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchFailsForNoCulture)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnSimpleCultureGroup)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { culture_groups = { cgroup1 } }");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5group = cgroup1");

	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnSimpleCultureFailsForWrongCultureGroup)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { culture_groups = { cgroup1 } } culture2 = { culture_groups = { cgroup2 } }");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5group = cgroup1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture2", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, groupMatchOnAnyOfSeveralGroups)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { culture_groups = { cgroup1 cgroup2 cgroup3 } }");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5group = cgroup3");

	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnLanguage)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { language = lang1_language } culture2 = { language = dialect1 }",
		 "lang1_language = { dialects = { dialect1 = {} } } lang2_language = {}");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5language = lang1_language");

	// Both speakers of the language and of its dialects are in.
	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture2", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnLanguageFailsForWrongLanguage)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { language = lang2_language } culture2 = { }", "lang1_language = {} lang2_language = {}");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5language = lang1_language");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture2", "", "", "")); // no language at all
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture3", "", "", "")); // no culture at all
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnDialect)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	const auto cultureLoader = loadCultures("culture1 = { language = lang1_language } culture2 = { language = dialect1 } culture3 = { language = dialect2 }",
		 "lang1_language = { dialects = { dialect1 = {} dialect2 = {} } }");

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5dialect = dialect1");

	// Only the dialect speakers, not the language as a whole nor its other dialects.
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture2", "", "", ""));
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture3", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligion)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionWorksForReligionWithoutGroup)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1");

	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionFailsForNoReligion)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionFailsForWrongReligion)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion2", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionGroup)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religiongroup = rgroup1");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionFailsForNoReligionGroup)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religiongroup = rgroup1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionFailsForWrongReligionGroup)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup2 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religiongroup = rgroup1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnReligionFailsForUnknownReligion)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religiongroup = rgroup1");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "garbage", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnOwner)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 owner = TAG");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", "TAG");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnOwnerFailsForWrongOwner)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 owner = TAG");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", "GAT"));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnOwnerFailsForNoOwner)
{
	V3::ClayManager clayManager;
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 owner = TAG");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnState)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = STATE_TEST_1");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = region_a");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnSuperRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = test_1_strategic_regions");

	const auto match = theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnRegionFailsForWrongState)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = STATE_TEST_2");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnRegionFailsForWrongRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = region_b");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnRegionFailsForWrongSuperRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = test_2_strategic_regions");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, regularMatchOnRegionFailsForNoRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = test_2_strategic_regions");

	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "", ""));
}

TEST(Mappers_CultureMappingRuleTests, invalidRegionsAreIgnoredButStillDontMatch)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = STATE_REMOVED_IN_1_15 region = STATE_TEST_1");

	EXPECT_EQ("vculture1", *theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_2", ""));
}

TEST(Mappers_CultureMappingRuleTests, regionalMatchOnRegion)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = test_1_strategic_regions");

	const auto match = theMapping.cultureRegionalMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, regionalMatchOnFailsForNoLoadedRegions)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1");

	EXPECT_FALSE(theMapping.cultureRegionalMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, regionalMatchSucceedsWithoutRegionsForNeoCultureOverrides)
{
	const auto clayManager = loadClay();
	EU5::ReligionLoader religionLoader;
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 neoculture_override = yes");

	EXPECT_EQ("vculture1", *theMapping.cultureRegionalMatch(clayManager, cultureLoader, religionLoader, "culture1", "", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, nonRegionalNonReligionsMatch)
{
	const auto clayManager = loadClay();
	const auto religionLoader = loadReligions("religion1 = { group = rgroup2 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1");

	const auto match = theMapping.cultureNonRegionalNonReligiousMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "STATE_TEST_1", "");
	ASSERT_TRUE(match);
	EXPECT_EQ("vculture1", *match);
}

TEST(Mappers_CultureMappingRuleTests, nonRegionalNonReligionsMatchOnFailsForLoadedRegions)
{
	const auto clayManager = loadClay();
	const auto religionLoader = loadReligions("religion1 = { group = rgroup2 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 region = STATE_TEST_1");

	EXPECT_FALSE(theMapping.cultureNonRegionalNonReligiousMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, nonRegionalNonReligionsMatchOnFailsForLoadedReligions)
{
	const auto clayManager = loadClay();
	const auto religionLoader = loadReligions("religion1 = { group = rgroup2 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1");

	EXPECT_FALSE(theMapping.cultureNonRegionalNonReligiousMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, nonRegionalNonReligionsMatchOnFailsForLoadedReligionGroups)
{
	const auto clayManager = loadClay();
	const auto religionLoader = loadReligions("religion1 = { group = rgroup2 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religiongroup = rgroup2");

	EXPECT_FALSE(theMapping.cultureNonRegionalNonReligiousMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "STATE_TEST_1", ""));
}

TEST(Mappers_CultureMappingRuleTests, religionMatchesByNameOrByGroup)
{
	V3::ClayManager clayManager;
	const auto religionLoader = loadReligions("religion1 = { group = rgroup1 } religion2 = { group = rgroup2 } religion3 = { group = rgroup3 }");
	EU5::CultureLoader cultureLoader;

	mappers::CultureMappingRule theMapping;
	theMapping.loadMappingRules("vic3 = vculture1 eu5 = culture1 eu5religion = religion1 eu5religiongroup = rgroup2");

	EXPECT_TRUE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion1", "", ""));
	EXPECT_TRUE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion2", "", ""));
	EXPECT_FALSE(theMapping.cultureMatch(clayManager, cultureLoader, religionLoader, "culture1", "religion3", "", ""));
}
