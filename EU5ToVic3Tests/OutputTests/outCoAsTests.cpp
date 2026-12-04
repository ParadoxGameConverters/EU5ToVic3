#include "Output/outCoAs/outCoAs.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(Output_CoAsTests, coatsOfArmsAreWrittenOutInFull)
{
	V3::CoatOfArms coa;
	coa.pattern = "pattern_solid.tga";
	coa.colors = {{"color1", "\"blue\""}, {"color2", "rgb { 10 20 30 }"}};
	V3::Emblem lion;
	lion.texture = "ce_lion.dds";
	lion.colors = {{"color1", "color2"}};
	lion.mask = {1, 2};
	lion.instances.emplace_back(V3::EmblemInstance{{0.5, 0.25}, {0.5, -0.5}, {}, 45.0, std::nullopt});
	lion.instances.emplace_back(V3::EmblemInstance{}); // Vic3's defaults.
	coa.coloredEmblems.emplace_back(lion);
	V3::Emblem seal;
	seal.texture = "te_seal.dds";
	coa.texturedEmblems.emplace_back(seal);
	V3::CoatOfArms sub;
	sub.parent = "eu5_sub_quartered";
	sub.colors = {{"color1", "\"red\""}};
	sub.instances.emplace_back(V3::EmblemInstance{{}, {0.5, 0.5}, {0.0, 0.5}, std::nullopt, 2.0});
	coa.subs.emplace_back(sub);

	std::stringstream output;
	OUT::outCoatsOfArms(output, {{"eu5_BJA", coa}, {"eu5_sub_quartered", V3::CoatOfArms{"pattern_solid.tga"}}});

	std::stringstream expected;
	expected << "eu5_BJA = {\n";
	expected << "\tpattern = \"pattern_solid.tga\"\n";
	expected << "\tcolor1 = \"blue\"\n";
	expected << "\tcolor2 = rgb { 10 20 30 }\n";
	expected << "\ttextured_emblem = {\n";
	expected << "\t\ttexture = \"te_seal.dds\"\n";
	expected << "\t}\n";
	expected << "\tcolored_emblem = {\n";
	expected << "\t\ttexture = \"ce_lion.dds\"\n";
	expected << "\t\tcolor1 = color2\n";
	expected << "\t\tmask = { 1 2 }\n";
	expected << "\t\tinstance = { position = { 0.5 0.25 } scale = { 0.5 -0.5 } rotation = 45 }\n";
	expected << "\t\tinstance = { }\n";
	expected << "\t}\n";
	expected << "\tsub = {\n";
	expected << "\t\tparent = \"eu5_sub_quartered\"\n";
	expected << "\t\tcolor1 = \"red\"\n";
	expected << "\t\tinstance = { scale = { 0.5 0.5 } offset = { 0 0.5 } depth = 2 }\n";
	expected << "\t}\n";
	expected << "}\n";
	expected << "eu5_sub_quartered = {\n";
	expected << "\tpattern = \"pattern_solid.tga\"\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}
