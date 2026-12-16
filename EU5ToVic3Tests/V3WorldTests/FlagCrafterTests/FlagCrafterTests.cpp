#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "FlagCrafter/FlagCrafter.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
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
// flag code naming a Vic3 coat, BJR uses BJA_republic with no variants of its own, XXX uses a flag EU5 never heard of, and DWT is a made up tribe with
// nothing but a map color. ABA and ABR both use Alba's flags; ABA is a plain republic, ABR a revolutionary one.
std::tuple<V3::FlagCrafter, std::map<std::string, std::shared_ptr<V3::Country>>> distributeFlags(const bool withEU5Textures = false)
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

	// YYY is NOR's colony, with a flag EU5 rolled at runtime and never saved.
	auto yyy = country("YYY", "flag = YYY");
	yyy->getSourceCountry()->setOverlord("NOR", "colonial_nation");
	yyy->setOverlord("NOR");

	std::map<std::string, std::shared_ptr<V3::Country>> countries{{"SWE", country("SWE", "flag = SWE")},
		 {"NOR", country("NOR", "")},
		 {"BJA", country("BJA", "flag = BJA government = { type = monarchy }")},
		 {"BJR", country("BJR", "flag = BJA_republic government = { type = monarchy }")},
		 {"FLC", country("FLC", "flag = FLC")},
		 {"XXX", country("XXX", "flag = NOPE")},
		 {"ABA", country("ABA", "flag = ABA government = { type = republic }")},
		 {"ABR", country("ABR", "flag = ABA government = { type = republic implemented_reforms = { { date = 1821.1.1 object = revolutionary_republic } } }")},
		 {"DWT", dwt},
		 {"YYY", yyy}};

	// Vic3 has no ce_eu5_only, but someone said its lion will do. ce_vic3_lacks_this is a stand-in that isn't there either.
	std::stringstream substitutionRules;
	substitutionRules << "colored_emblems = {\n";
	substitutionRules << "\tlink = { eu5 = ce_eu5_only.dds vic3 = ce_lion.dds }\n";
	substitutionRules << "\tlink = { eu5 = ce_missing_everywhere.dds vic3 = ce_vic3_lacks_this.dds }\n";
	substitutionRules << "}\n";

	V3::FlagCrafter flagCrafter;
	flagCrafter.loadAvailableFlags(vic3FS);
	if (withEU5Textures)
		flagCrafter.loadEU5Textures(eu5FS);
	flagCrafter.loadSubstitutionRules(substitutionRules);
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

	// BJA is a monarchy, so it uses BJA as one. EU5 would use BJA_republic if it were a republic, so Vic3 will too. The rest we craft.
	EXPECT_THAT(countries.at("BJA")->getFlags(),
		 testing::UnorderedElementsAre(testing::Pair(V3::FlagCrafter::Default, "eu5_BJA"),
			  testing::Pair(V3::FlagCrafter::Monarchy, "eu5_BJA"),
			  testing::Pair(V3::FlagCrafter::Republic, "eu5_BJA_republic"),
			  testing::Pair(V3::FlagCrafter::Communist, "eu5_BJA_crafted_communist"),
			  testing::Pair(V3::FlagCrafter::Fascist, "eu5_BJA_crafted_fascist")));

	ASSERT_TRUE(flagCrafter.getCoatsOfArms().contains("eu5_BJA"));
	const auto& coa = flagCrafter.getCoatsOfArms().at("eu5_BJA");
	EXPECT_EQ("pattern_solid.tga", coa.pattern); // EU5's pattern_solid.dds is Vic3's pattern_solid.tga.
	EXPECT_THAT(coa.colors,
		 testing::UnorderedElementsAre(testing::Pair("color1", "\"blue\""), // Vic3 knows blue.
			  testing::Pair("color2", "rgb { 10 20 30 }")));					  // Vic3 doesn't know map_blue_bjarkey, EU5 tells us what it is.
	// te_eu5_only is EU5's own picture and nobody named a stand-in. Not even EU5 has it here, so it becomes a plain charge in color2,
	// drawn first, as textured emblems are.
	EXPECT_TRUE(coa.texturedEmblems.empty());
	ASSERT_EQ(2, coa.coloredEmblems.size());
	EXPECT_EQ("ce_circle.dds", coa.coloredEmblems[0].texture);
	EXPECT_THAT(coa.coloredEmblems[0].colors, testing::ElementsAre(testing::Pair("color1", "color2")));
	EXPECT_EQ("ce_lion.dds", coa.coloredEmblems[1].texture); // Vic3 has its own lion.
	EXPECT_THAT(coa.coloredEmblems[1].colors, testing::ElementsAre(testing::Pair("color1", "color2")));
	ASSERT_EQ(1, coa.coloredEmblems[1].instances.size());
	EXPECT_THAT(coa.coloredEmblems[1].instances[0].position, testing::ElementsAre(0.5, 0.25));
	EXPECT_THAT(coa.coloredEmblems[1].instances[0].scale, testing::ElementsAre(0.5, -0.5));
	EXPECT_EQ(45, coa.coloredEmblems[1].instances[0].rotation);
}

TEST(V3World_FlagCrafterTests, vic3RepublicsUseEU5sRevolutionaryFlags)
{
	const auto [flagCrafter, countries] = distributeFlags();

	// A plain republic keeps its civic flag for now, but a Vic3 republic looks like EU5's revolutionary ones.
	EXPECT_THAT(countries.at("ABA")->getFlags(),
		 testing::UnorderedElementsAre(testing::Pair(V3::FlagCrafter::Default, "eu5_ABA"),
			  testing::Pair(V3::FlagCrafter::Monarchy, "eu5_ABA"),
			  testing::Pair(V3::FlagCrafter::Republic, "eu5_ABA_revolutionary_republic"),
			  testing::Pair(V3::FlagCrafter::Communist, "eu5_ABA_crafted_communist"),
			  testing::Pair(V3::FlagCrafter::Fascist, "eu5_ABA_crafted_fascist")));

	// A revolutionary republic uses the tricolor from the start. Should it crown a king or a pope, it goes back to the civic flag.
	EXPECT_THAT(countries.at("ABR")->getFlags(),
		 testing::UnorderedElementsAre(testing::Pair(V3::FlagCrafter::Default, "eu5_ABA_revolutionary_republic"),
			  testing::Pair(V3::FlagCrafter::Monarchy, "eu5_ABA"),
			  testing::Pair(V3::FlagCrafter::Theocracy, "eu5_ABA"),
			  testing::Pair(V3::FlagCrafter::Republic, "eu5_ABA_revolutionary_republic"),
			  testing::Pair(V3::FlagCrafter::Communist, "eu5_ABA_revolutionary_republic_crafted_communist"),
			  testing::Pair(V3::FlagCrafter::Fascist, "eu5_ABA_revolutionary_republic_crafted_fascist")));
}

TEST(V3World_FlagCrafterTests, eu5OnlyTexturesBecomeVic3StandIns)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto [flagCrafter, countries] = distributeFlags();
	std::cout.rdbuf(stdOutBuf);

	const auto& republic = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic");
	// Nobody has a stand-in for pattern_eu5_only, so it's a plain field.
	EXPECT_EQ("pattern_solid.tga", republic.pattern);
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[DEBUG]     EU5 coat of arms BJA_republic has pattern pattern_eu5_only.dds that neither Vic3 nor the EU5 installation has, "
								  "and coa_substitutions.txt doesn't know. Using pattern_solid.tga."));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr(" EU5 textures are in neither Vic3, EU5 nor coa_substitutions.txt. Coats of arms that use them got plain stand-ins."));
	// coa_substitutions.txt says Vic3's lion stands in for ce_eu5_only. It keeps its colors.
	ASSERT_EQ(1, republic.coloredEmblems.size());
	EXPECT_EQ("ce_lion.dds", republic.coloredEmblems[0].texture);
	EXPECT_THAT(republic.coloredEmblems[0].colors, testing::ElementsAre(testing::Pair("color1", "\"white\"")));
}

TEST(V3World_FlagCrafterTests, subParentsTravelAlongAndLostEmblemsBecomePlainCharges)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto [flagCrafter, countries] = distributeFlags();
	std::cout.rdbuf(stdOutBuf);

	const auto& republic = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic");
	ASSERT_EQ(1, republic.subs.size());
	EXPECT_EQ("eu5_sub_quartered", republic.subs[0].parent);
	EXPECT_THAT(republic.subs[0].colors, testing::ElementsAre(testing::Pair("color1", "\"blue\"")));
	ASSERT_EQ(1, republic.subs[0].instances.size());
	EXPECT_THAT(republic.subs[0].instances[0].offset, testing::ElementsAre(0.0, 0.0));

	// The parent comes along. Its emblems exist nowhere, and the stand-in named for one isn't in Vic3 either, so both become plain roundels in
	// the same spots.
	ASSERT_TRUE(flagCrafter.getCoatsOfArms().contains("eu5_sub_quartered"));
	const auto& parent = flagCrafter.getCoatsOfArms().at("eu5_sub_quartered");
	EXPECT_TRUE(parent.texturedEmblems.empty());
	ASSERT_EQ(2, parent.coloredEmblems.size());
	EXPECT_EQ("ce_circle.dds", parent.coloredEmblems[0].texture); // was te_missing_everywhere.dds
	ASSERT_EQ(1, parent.coloredEmblems[0].instances.size());
	EXPECT_THAT(parent.coloredEmblems[0].instances[0].position, testing::ElementsAre(0.25, 0.25));
	EXPECT_EQ("ce_circle.dds", parent.coloredEmblems[1].texture); // was ce_missing_everywhere.dds
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] coa_substitutions.txt swaps colored_emblems ce_missing_everywhere.dds for ce_vic3_lacks_this.dds, which "
								  "Vic3 doesn't have. Check the file, ignoring that line."));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[DEBUG]     EU5 coat of arms sub_quartered has emblem ce_missing_everywhere.dds that neither Vic3 nor the EU5 installation has, "
								  "and coa_substitutions.txt doesn't know. Drawing ce_circle.dds instead."));
}

TEST(V3World_FlagCrafterTests, theFlaglessGetAGeneratedCoat)
{
	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto [flagCrafter, countries] = distributeFlags();
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(countries.at("XXX")->getFlags(), testing::ElementsAre(testing::Pair(V3::FlagCrafter::Default, "converter_XXX")));
	EXPECT_THAT(log.str(), testing::HasSubstr("[DEBUG]     XXX (EU5 XXX) has no coat of arms we can carry over. Making one up."));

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

TEST(V3World_FlagCrafterTests, generatedColonyCoatsCarryTheirOverlordsInTheCanton)
{
	const auto [flagCrafter, countries] = distributeFlags();

	EXPECT_THAT(countries.at("YYY")->getFlags(), testing::ElementsAre(testing::Pair(V3::FlagCrafter::Default, "converter_YYY")));
	const auto& coa = flagCrafter.getCoatsOfArms().at("converter_YYY");
	ASSERT_EQ(1, coa.subs.size());
	EXPECT_EQ("NOR", coa.subs[0].parent); // NOR is a bare Vic3 coat.
	ASSERT_EQ(1, coa.subs[0].instances.size());
	EXPECT_THAT(coa.subs[0].instances[0].scale, testing::ElementsAre(0.5, 0.5));
	EXPECT_THAT(coa.subs[0].instances[0].offset, testing::ElementsAre(0.0, 0.0));

	// Non-colonies get no canton.
	EXPECT_TRUE(flagCrafter.getCoatsOfArms().at("converter_XXX").subs.empty());
}

TEST(V3World_FlagCrafterTests, eu5TexturesVic3LacksComeAlongFromTheInstallation)
{
	const auto [flagCrafter, countries] = distributeFlags(true);

	// pattern_eu5_only and ce_eu5_only are EU5's own, so they're drawn as they are, and copied. No stand-in lion.
	const auto& republic = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic");
	EXPECT_EQ("pattern_eu5_only.dds", republic.pattern);
	ASSERT_EQ(1, republic.coloredEmblems.size());
	EXPECT_EQ("ce_eu5_only.dds", republic.coloredEmblems[0].texture);

	const auto& textures = flagCrafter.getEU5TexturesToCopy();
	ASSERT_TRUE(textures.contains("patterns"));
	EXPECT_THAT(textures.at("patterns"), testing::ElementsAre(testing::Key("pattern_eu5_only.dds")));
	ASSERT_TRUE(textures.contains("colored_emblems"));
	EXPECT_THAT(textures.at("colored_emblems"), testing::ElementsAre(testing::Key("ce_eu5_only.dds"))); // Vic3 has its own lion.
	EXPECT_EQ("ce_eu5_only.dds", textures.at("colored_emblems").at("ce_eu5_only.dds").filename().string());

	// Without them, there's nothing to copy.
	const auto [plainFlagCrafter, plainCountries] = distributeFlags();
	EXPECT_TRUE(plainFlagCrafter.getEU5TexturesToCopy().empty());
}

TEST(V3World_FlagCrafterTests, coatsWithoutVariantsGetAllFourCrafted)
{
	const auto [flagCrafter, countries] = distributeFlags(true);

	// BJR uses BJA_republic, which has no variants in EU5. It uses it as a monarchy, and we craft the rest around its main charge.
	EXPECT_THAT(countries.at("BJR")->getFlags(),
		 testing::UnorderedElementsAre(testing::Pair(V3::FlagCrafter::Default, "eu5_BJA_republic"),
			  testing::Pair(V3::FlagCrafter::Monarchy, "eu5_BJA_republic"),
			  testing::Pair(V3::FlagCrafter::Republic, "eu5_BJA_republic_crafted_republic"),
			  testing::Pair(V3::FlagCrafter::Communist, "eu5_BJA_republic_crafted_communist"),
			  testing::Pair(V3::FlagCrafter::Fascist, "eu5_BJA_republic_crafted_fascist")));

	// Republic: the coat's color2 (white, as it has none) between bands of its color1, and its charge in the middle in its own colors.
	const auto& republic = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic_crafted_republic");
	EXPECT_EQ("pattern_solid.tga", republic.pattern);
	EXPECT_EQ("\"white\"", republic.colors.at("color1"));
	ASSERT_EQ(1, republic.coloredEmblems.size()); // Vic3 here has no tricolor bands to draw.
	EXPECT_EQ("ce_eu5_only.dds", republic.coloredEmblems[0].texture);
	EXPECT_THAT(republic.coloredEmblems[0].colors, testing::ElementsAre(testing::Pair("color1", "\"white\"")));
	ASSERT_EQ(1, republic.coloredEmblems[0].instances.size());
	EXPECT_THAT(republic.coloredEmblems[0].instances[0].position, testing::ElementsAre(0.5, 0.5));

	// Communist: red, the charge in gold.
	const auto& communist = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic_crafted_communist");
	EXPECT_EQ("\"red\"", communist.colors.at("color1"));
	ASSERT_EQ(1, communist.coloredEmblems.size()); // and no star, as Vic3 here has none.
	EXPECT_EQ("ce_eu5_only.dds", communist.coloredEmblems[0].texture);
	EXPECT_THAT(communist.coloredEmblems[0].colors, testing::ElementsAre(testing::Pair("color1", "rgb { 240 200 20 }")));

	// Fascist: the coat's red, a white disc, and the charge on it in black.
	const auto& fascist = flagCrafter.getCoatsOfArms().at("eu5_BJA_republic_crafted_fascist");
	EXPECT_EQ("\"red\"", fascist.colors.at("color1"));
	ASSERT_EQ(2, fascist.coloredEmblems.size());
	EXPECT_EQ("ce_circle.dds", fascist.coloredEmblems[0].texture);
	EXPECT_THAT(fascist.coloredEmblems[0].colors, testing::Contains(testing::Pair("color1", "\"white\"")));
	EXPECT_EQ("ce_eu5_only.dds", fascist.coloredEmblems[1].texture);
	EXPECT_THAT(fascist.coloredEmblems[1].colors, testing::ElementsAre(testing::Pair("color1", "\"black\"")));
	EXPECT_THAT(fascist.coloredEmblems[1].instances[0].scale, testing::ElementsAre(0.4, 0.4));
}
