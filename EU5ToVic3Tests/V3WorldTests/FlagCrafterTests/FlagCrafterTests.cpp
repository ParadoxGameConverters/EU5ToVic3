#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "FlagCrafter/FlagCrafter.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <ranges>
#include <tuple>

namespace
{
const auto vic3FS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});
const auto eu5FS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
const date conversionDate("1337.4.1");

// Vic3 knows its tinctures by name. EU5 knows a few more of its own.
EU5::NamedColorLoader prepEU5Colors()
{
	for (const auto& color: {"blue", "red", "white", "black"})
		laFabricaDeColor.addNamedColor(color, commonItems::Color(std::array{1, 2, 3}));
	std::stringstream input;
	input << "colors = { map_blue_bjarkey = rgb { 10 20 30 } }\n";
	EU5::NamedColorLoader colorLoader;
	colorLoader.loadNamedColors(input);
	return colorLoader;
}

std::shared_ptr<V3::Country> country(const std::string& tag, const std::optional<std::string>& eu5Script = std::nullopt)
{
	auto country = std::make_shared<V3::Country>();
	country->setTag(tag);
	if (eu5Script)
	{
		std::stringstream input(*eu5Script);
		auto eu5Country = std::make_shared<EU5::Country>(input, 1);
		eu5Country->setTag(tag);
		country->setSourceCountry(eu5Country);
	}
	return country;
}

// SWE and NOR are vanilla Vic3 flags (a flag definition list and a bare coat), BJA has an EU5 coat with a republican variant, FLC has a
// flag code naming a Vic3 coat, XXX flies a flag EU5 never heard of, and DWT is a made up tribe with nothing but a map color.
std::tuple<V3::FlagCrafter, std::map<std::string, std::shared_ptr<V3::Country>>> distributeFlags()
{
	const auto eu5Colors = prepEU5Colors();
	EU5::CoatOfArmsLoader coatOfArmsLoader;
	coatOfArmsLoader.loadCoatsOfArms(eu5FS);
	EU5::FlagDefinitionLoader flagDefinitionLoader;
	flagDefinitionLoader.loadFlagDefinitions(eu5FS);

	std::stringstream mappingRules;
	mappingRules << "link = { eu5 = FLC vic3 = FLC flag_code = vanilla_blazon }\n";
	mappers::CountryMapper countryMapper;
	countryMapper.loadMappingRules(mappingRules);
	std::stringstream flcInput;
	auto flc = std::make_shared<EU5::Country>(flcInput, 2);
	flc->setTag("FLC");
	EXPECT_EQ("FLC", countryMapper.assignV3TagToEU5Country(flc));

	auto dwt = country("DWT");
	V3::ProcessedData data;
	data.color = commonItems::Color(std::array{200, 10, 10});
	dwt->setProcessedData(data);

	std::map<std::string, std::shared_ptr<V3::Country>> countries{{"SWE", country("SWE", "flag = SWE")},
		 {"NOR", country("NOR", "")},
		 {"BJA", country("BJA", "flag = BJA government = { type = monarchy }")},
		 {"FLC", country("FLC", "flag = FLC")},
		 {"XXX", country("XXX", "flag = NOPE")},
		 {"DWT", dwt}};

	V3::FlagCrafter flagCrafter;
	flagCrafter.loadAvailableFlags(vic3FS);
	flagCrafter.distributeAvailableFlags(countries,
		 countryMapper,
		 coatOfArmsLoader,
		 flagDefinitionLoader,
		 eu5Colors.getColorFactory(),
		 "age_1_traditions",
		 conversionDate);
	return {flagCrafter, countries};
}
} // namespace

TEST(V3World_FlagCrafterTests, vanillaFlagsStayVanilla)
{
	const auto [flagCrafter, countries] = distributeFlags();

	EXPECT_TRUE(countries.at("SWE")->getFlags().empty()); // Vic3 has a flag definition list for SWE.
	EXPECT_TRUE(countries.at("NOR")->getFlags().empty()); // and a bare coat of arms for NOR.
	EXPECT_FALSE(flagCrafter.getCoatsOfArms().contains("eu5_SWE"));
}

TEST(V3World_FlagCrafterTests, flagCodesPickVic3Coats)
{
	const auto [flagCrafter, countries] = distributeFlags();

	EXPECT_THAT(countries.at("FLC")->getFlags(), testing::ElementsAre(testing::Pair(V3::FlagCrafter::Default, "vanilla_blazon")));
}

TEST(V3World_FlagCrafterTests, eu5CoatsAreCarriedOverWithGovernmentVariants)
{
	const auto [flagCrafter, countries] = distributeFlags();

	// BJA is a monarchy. EU5 would fly BJA_republic if it were a republic, so Vic3 will too.
	EXPECT_THAT(countries.at("BJA")->getFlags(),
		 testing::UnorderedElementsAre(testing::Pair(V3::FlagCrafter::Default, "eu5_BJA"), testing::Pair(V3::FlagCrafter::Republic, "eu5_BJA_republic")));

	ASSERT_TRUE(flagCrafter.getCoatsOfArms().contains("eu5_BJA"));
	const auto& coa = flagCrafter.getCoatsOfArms().at("eu5_BJA");
	EXPECT_EQ("pattern_solid.tga", coa.pattern); // EU5's pattern_solid.dds is Vic3's pattern_solid.tga.
	EXPECT_THAT(coa.colors,
		 testing::UnorderedElementsAre(testing::Pair("color1", "\"blue\""), // Vic3 knows blue.
			  testing::Pair("color2", "rgb { 10 20 30 }")));					  // Vic3 doesn't know map_blue_bjarkey, EU5 tells us what it is.
	ASSERT_EQ(1, coa.coloredEmblems.size());
	EXPECT_EQ("ce_lion.dds", coa.coloredEmblems[0].texture); // Vic3 has its own lion.
	EXPECT_THAT(coa.coloredEmblems[0].colors, testing::ElementsAre(testing::Pair("color1", "color2")));
	ASSERT_EQ(1, coa.coloredEmblems[0].instances.size());
	EXPECT_THAT(coa.coloredEmblems[0].instances[0].position, testing::ElementsAre(0.5, 0.25));
	EXPECT_THAT(coa.coloredEmblems[0].instances[0].scale, testing::ElementsAre(0.5, -0.5));
	EXPECT_EQ(45, coa.coloredEmblems[0].instances[0].rotation);
	ASSERT_EQ(1, coa.texturedEmblems.size());
	EXPECT_EQ("te_eu5_only.dds", coa.texturedEmblems[0].texture); // copied over, see below.
}

TEST(V3World_FlagCrafterTests, missingTexturesAreCopiedFromEU5)
{
	const auto [flagCrafter, countries] = distributeFlags();

	EXPECT_THAT(flagCrafter.getTexturesToCopy(),
		 testing::UnorderedElementsAre(testing::Key(std::filesystem::path("gfx/coat_of_arms/textured_emblems/te_eu5_only.dds")),
			  testing::Key(std::filesystem::path("gfx/coat_of_arms/patterns/pattern_eu5_only.dds")),
			  testing::Key(std::filesystem::path("gfx/coat_of_arms/colored_emblems/ce_eu5_only.dds"))));
	for (const auto& source: flagCrafter.getTexturesToCopy() | std::views::values)
		EXPECT_TRUE(std::filesystem::exists(source));
}

TEST(V3World_FlagCrafterTests, subParentsTravelAlongAndLostEmblemsAreDropped)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto [flagCrafter, countries] = distributeFlags();
	std::cout.rdbuf(stdOutBuf);

	const auto& republic = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic");
	EXPECT_EQ("pattern_eu5_only.dds", republic.pattern);
	ASSERT_EQ(1, republic.subs.size());
	EXPECT_EQ("eu5_sub_quartered", republic.subs[0].parent);
	EXPECT_THAT(republic.subs[0].colors, testing::ElementsAre(testing::Pair("color1", "\"blue\"")));
	ASSERT_EQ(1, republic.subs[0].instances.size());
	EXPECT_THAT(republic.subs[0].instances[0].offset, testing::ElementsAre(0.0, 0.0));

	// The parent comes along. Its emblem exists nowhere, so it's gone.
	ASSERT_TRUE(flagCrafter.getCoatsOfArms().contains("eu5_sub_quartered"));
	EXPECT_TRUE(flagCrafter.getCoatsOfArms().at("eu5_sub_quartered").coloredEmblems.empty());
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] EU5 coat of arms sub_quartered has emblem ce_missing_everywhere.dds that exists nowhere. Dropping it."));
}

TEST(V3World_FlagCrafterTests, theFlaglessGetAGeneratedCoat)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto [flagCrafter, countries] = distributeFlags();
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(countries.at("XXX")->getFlags(), testing::ElementsAre(testing::Pair(V3::FlagCrafter::Default, "converter_XXX")));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] XXX (EU5 XXX) has no coat of arms we can carry over. Making one up."));

	EXPECT_THAT(countries.at("DWT")->getFlags(), testing::ElementsAre(testing::Pair(V3::FlagCrafter::Default, "converter_DWT")));
	const auto& coa = flagCrafter.getCoatsOfArms().at("converter_DWT");
	EXPECT_EQ("rgb { 200 10 10 }", coa.colors.at("color1")); // its map color.
	EXPECT_EQ("\"white\"", coa.colors.at("color2"));			// whatever stands out on it.
	// Everything it draws exists in Vic3.
	EXPECT_THAT(coa.pattern, testing::AnyOf("pattern_solid.tga", "pattern_vertical_split_01.tga"));
	for (const auto& emblem: coa.coloredEmblems)
		EXPECT_EQ("ce_circle.dds", emblem.texture);
}

TEST(V3World_FlagCrafterTests, generatedCoatsAreTheSameEveryRun)
{
	const auto [flagCrafter, countries] = distributeFlags();
	const auto [otherFlagCrafter, otherCountries] = distributeFlags();

	const auto& coa = flagCrafter.getCoatsOfArms().at("converter_XXX");
	const auto& otherCoa = otherFlagCrafter.getCoatsOfArms().at("converter_XXX");
	EXPECT_EQ(coa.pattern, otherCoa.pattern);
	EXPECT_EQ(coa.colors, otherCoa.colors);
	EXPECT_EQ(coa.coloredEmblems.size(), otherCoa.coloredEmblems.size());
}
