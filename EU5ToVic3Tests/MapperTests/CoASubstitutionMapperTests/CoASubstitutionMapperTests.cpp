#include "CoASubstitutionMapper/CoASubstitutionMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_CoASubstitutionMapperTests, mapperDefaultsToEmpty)
{
	const mappers::CoASubstitutionMapper mapper;

	EXPECT_EQ(0, mapper.getSubstitutionCount());
	EXPECT_FALSE(mapper.getVic3Texture("colored_emblems", "ce_lion_holding_axe.dds"));
}

TEST(Mappers_CoASubstitutionMapperTests, substitutesCanBeFoundPerSection)
{
	std::stringstream input;
	input << "colored_emblems = {\n";
	input << "\tlink = { eu5 = ce_lion_holding_axe.dds eu5 = ce_lion_wide.dds vic3 = ce_lion_rampant.dds } # several eu5 in one link\n";
	input << "}\n";
	input << "textured_emblems = {\n";
	input << "\tlink = { eu5 = te_knight_lithuania.dds vic3 = te_vytis.dds }\n";
	input << "}\n";
	input << "patterns = {\n";
	input << "\tlink = { eu5 = pattern_per_fess_shield.dds vic3 = pattern_horizontal_split_01.tga }\n";
	input << "}\n";
	mappers::CoASubstitutionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(4, mapper.getSubstitutionCount());
	EXPECT_EQ("ce_lion_rampant.dds", mapper.getVic3Texture("colored_emblems", "ce_lion_holding_axe.dds"));
	EXPECT_EQ("ce_lion_rampant.dds", mapper.getVic3Texture("colored_emblems", "ce_lion_wide.dds"));
	EXPECT_EQ("te_vytis.dds", mapper.getVic3Texture("textured_emblems", "te_knight_lithuania.dds"));
	EXPECT_EQ("pattern_horizontal_split_01.tga", mapper.getVic3Texture("patterns", "pattern_per_fess_shield.dds"));
}

TEST(Mappers_CoASubstitutionMapperTests, sectionsNeverMix)
{
	std::stringstream input;
	input << "colored_emblems = { link = { eu5 = ce_lion_wide.dds vic3 = ce_lion_rampant.dds } }\n";
	mappers::CoASubstitutionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getVic3Texture("textured_emblems", "ce_lion_wide.dds")); // a colored emblem is no textured one.
	EXPECT_FALSE(mapper.getVic3Texture("patterns", "ce_lion_wide.dds"));
}

TEST(Mappers_CoASubstitutionMapperTests, firstLinkWins)
{
	std::stringstream input;
	input << "patterns = {\n";
	input << "\tlink = { eu5 = pattern_chief_shield.dds vic3 = pattern_horizontal_split_01.tga }\n";
	input << "\tlink = { eu5 = pattern_chief_shield.dds vic3 = pattern_solid.tga } # hand-tuned too late\n";
	input << "}\n";
	mappers::CoASubstitutionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("pattern_horizontal_split_01.tga", mapper.getVic3Texture("patterns", "pattern_chief_shield.dds"));
}

TEST(Mappers_CoASubstitutionMapperTests, junkIsIgnored)
{
	std::stringstream input;
	input << "bananas = { link = { eu5 = ce_banana.dds vic3 = ce_circle.dds } }\n"; // no such section.
	input << "colored_emblems = {\n";
	input << "\tlink = { eu5 = ce_orphan.dds }\n";							  // nothing to stand in.
	input << "\tlink = { vic3 = ce_circle.dds }\n";							  // nothing to stand in for.
	input << "\tlink = { }\n";														  // nothing at all.
	input << "\tlink = none\n";													  // the usual junk.
	input << "\tbanana = { eu5 = ce_lion.dds vic3 = ce_circle.dds }\n"; // not a link.
	input << "\tlink = { eu5 = ce_lion_wide.dds vic3 = ce_lion_rampant.dds weird = 7 }\n";
	input << "}\n";
	input << "patterns = 7\n";
	mappers::CoASubstitutionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(1, mapper.getSubstitutionCount());
	EXPECT_EQ("ce_lion_rampant.dds", mapper.getVic3Texture("colored_emblems", "ce_lion_wide.dds"));
	EXPECT_FALSE(mapper.getVic3Texture("colored_emblems", "ce_banana.dds"));
	EXPECT_FALSE(mapper.getVic3Texture("colored_emblems", "ce_orphan.dds"));
	EXPECT_FALSE(mapper.getVic3Texture("colored_emblems", "ce_lion.dds"));
}

TEST(Mappers_CoASubstitutionMapperTests, rulesCanBeLoadedFromFile)
{
	mappers::CoASubstitutionMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/coa_substitutions.txt");

	EXPECT_EQ("ce_lion_rampant.dds", mapper.getVic3Texture("colored_emblems", "ce_lion_holding_axe.dds"));
	EXPECT_EQ("te_vytis.dds", mapper.getVic3Texture("textured_emblems", "te_knight_lithuania.dds"));
	EXPECT_EQ("pattern_solid.tga", mapper.getVic3Texture("patterns", "placeholder_flag.dds"));
}
