#include "CommonFunctions.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

EU5::ReligionLoader prepReligionLoader()
{
	const commonItems::Color::Factory colorFactory;
	EU5::ReligionLoader religionLoader;
	std::stringstream groups;
	groups << "vanilla_group_1 = {} mod_group_1 = {} mod_group_2 = {} iconless_group = {} unmapped_group = {}";
	religionLoader.loadReligionGroups(groups, colorFactory);
	std::stringstream religions;
	religions << "religion_2 = { group = mod_group_1 }\n";
	religions << "shamanism = { group = vanilla_group_1 }\n";
	religions << "eu5_heresy = { group = mod_group_2 color = rgb { 135 55 140 } }\n";
	religions << "iconless_heresy = { group = iconless_group }\n";
	religions << "lost_heresy = { group = unmapped_group }\n";
	religions << "groupless_heresy = { }\n";
	religionLoader.loadReligions(religions, colorFactory);
	return religionLoader;
}
} // namespace

TEST(Mappers_ReligionMapperTests, religionsCanBeRetrieved)
{
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/religion_map.txt");

	EXPECT_EQ("catholic", *mapper.getV3Religion("catholic"));
	EXPECT_EQ("catholic", *mapper.getV3Religion("insular_celtic"));
	EXPECT_EQ("protestant", *mapper.getV3Religion("protestant"));
	EXPECT_EQ("protestant", *mapper.getV3Religion("reformed"));
	EXPECT_EQ("protestant", *mapper.getV3Religion("anglican"));
}

TEST(Mappers_ReligionMapperTests, MisMapReturnsNullopt)
{
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/religion_map.txt");

	EXPECT_EQ(std::nullopt, mapper.getV3Religion("unmapped"));
	EXPECT_EQ(std::nullopt, mapper.getV3Religion("lonely")); // one-sided links are dropped.
	EXPECT_EQ(std::nullopt, mapper.getV3Religion(""));
}

TEST(Mappers_ReligionMapperTests, ReligionsMappingsCanBeExpanded)
{
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/religion_map.txt");

	const std::map<std::string, EU5::Religion> additionalReligions = {{"additional1", EU5::Religion("additional1")},
		 {"additional2", EU5::Religion("additional2")},
		 {"catholic", EU5::Religion("catholic")}};

	mapper.expandReligionMappings(additionalReligions);

	EXPECT_EQ("additional1", mapper.getV3Religion("additional1"));
	EXPECT_EQ("additional2", mapper.getV3Religion("additional2"));
	EXPECT_EQ("catholic", mapper.getV3Religion("catholic")); // mapped ones stay as they are
}

TEST(Mappers_ReligionMapperTests, ReligiousDefsCanBeGenerated)
{
	const auto religionLoader = prepReligionLoader();

	std::stringstream input;
	input << commonItems::utf8BOM << "l_english:\n";
	input << " religion_2: \"The Religion 2\"\n";
	input << " eu5_heresy: \"The Heresy\"\n";
	EU5::EU5LocalizationLoader locs;
	locs.loadLocalizations(input);

	mappers::ReligionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/religion_map.txt");
	mapper.expandReligionMappings(religionLoader.getAllReligions());
	mapper.generateReligionDefinitions(modFS, "TestFiles/configurables/religion_group_map.txt", religionLoader.getAllReligions(), locs);

	// eu5 religion_2 is mapped into vic3's religion_2 which has preset defs:
	const auto& religion2 = mapper.getV3ReligionDefinitions().at("religion_2");
	EXPECT_EQ("religion_2", religion2.name);
	EXPECT_EQ("gfx/interface/icons/religion_icons/religion_2.dds", religion2.texture);
	EXPECT_EQ("religiontrait_2", religion2.heritage);
	EXPECT_EQ(commonItems::Color(std::array{4, 5, 6}), *religion2.color);
	EXPECT_TRUE(religion2.taboos.empty());
	EXPECT_TRUE(religion2.locBlock.empty()); // no locs since this is a preset def!

	// eu5_heresy is unmapped and generated via its group (mod_group_2):
	// link = { vic3 = religiontrait_3 eu5 = mod_group_2 eu5 = mod_group_3 icon = religion_2 taboo = liquor taboo = wine }
	const auto& heresy = mapper.getV3ReligionDefinitions().at("eu5_heresy");
	EXPECT_EQ("eu5_heresy", heresy.name);
	EXPECT_EQ("gfx/interface/icons/religion_icons/religion_2.dds", heresy.texture); // from group icon
	EXPECT_EQ("religiontrait_3", heresy.heritage);											  // from group
	EXPECT_EQ(commonItems::Color(std::array{135, 55, 140}), *heresy.color);			  // from eu5 defs
	EXPECT_THAT(heresy.taboos, testing::UnorderedElementsAre("liquor", "wine"));	  // from group
	EXPECT_EQ("The Heresy", heresy.locBlock.at("english"));

	// Vic3 religions nobody maps to are kept too.
	EXPECT_TRUE(mapper.getV3ReligionDefinitions().contains("religion_3"));
	EXPECT_TRUE(mapper.getV3ReligionDefinitions().contains("animist"));
	EXPECT_FALSE(mapper.getV3ReligionDefinitions().contains("broken_religion"));
}

TEST(Mappers_ReligionMapperTests, OneKnownEU5ReligionInARuleIsEnough)
{
	const auto religionLoader = prepReligionLoader();
	std::stringstream input;
	input << "link = { vic3 = new_faith eu5 = a_missing_heresy eu5 = eu5_heresy }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	mapper.generateReligionDefinitions(modFS, "TestFiles/configurables/religion_group_map.txt", religionLoader.getAllReligions(), EU5::EU5LocalizationLoader());
	std::cout.rdbuf(cout_buffer);

	EXPECT_EQ("religiontrait_3", mapper.getV3ReligionDefinitions().at("new_faith").heritage);
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("new_faith")));
}

TEST(Mappers_ReligionMapperTests, BrokenReligionsGetFallbacksAndWarnings)
{
	const auto religionLoader = prepReligionLoader();
	EU5::EU5LocalizationLoader locs;

	mappers::ReligionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/religion_map.txt");
	mapper.expandReligionMappings(religionLoader.getAllReligions());

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	mapper.generateReligionDefinitions(modFS, "TestFiles/configurables/religion_group_map.txt", religionLoader.getAllReligions(), locs);
	std::cout.rdbuf(cout_buffer);

	// A group nobody mapped, or no group at all: indigenous heritage, animist icon.
	const auto& lost = mapper.getV3ReligionDefinitions().at("lost_heresy");
	EXPECT_EQ("heritage_indigenous", lost.heritage);
	EXPECT_EQ("gfx/interface/icons/religion_icons/animist.dds", lost.texture);
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Religion lost_heresy is using EU5 religion group "unmapped_group" which isn't mapped.)"));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr("[WARNING] 2 religions belong to EU5 religion groups that aren't in religion_group_map.txt. They got heritage_indigenous."));
	const auto& groupless = mapper.getV3ReligionDefinitions().at("groupless_heresy");
	EXPECT_EQ("heritage_indigenous", groupless.heritage);

	// A group pointing to an icon of a religion that doesn't exist.
	const auto& iconless = mapper.getV3ReligionDefinitions().at("iconless_heresy");
	EXPECT_EQ("religiontrait_4", iconless.heritage);
	EXPECT_EQ("gfx/interface/icons/religion_icons/animist.dds", iconless.texture);
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Religion iconless_heresy has a misdefined icon!)"));

	// A rule pointing to nothing on either side.
	EXPECT_FALSE(mapper.getV3ReligionDefinitions().contains("phantom_religion"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Religion phantom_religion (from EU5 phantom) has neither a Vic3 definition nor an EU5 one)"));
}