#include "Output/outReligions/outReligions.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_OutReligionsTests, ReligionIsWrittenAsReplaceOrCreate)
{
	mappers::ReligionDef religion;
	religion.name = "lollard";
	religion.texture = "gfx/interface/icons/religion_icons/protestant.dds";
	religion.heritage = "heritage_christian";
	religion.color = commonItems::Color(std::array{1, 2, 3});
	religion.taboos = {"liquor", "wine"};

	std::stringstream output;
	OUT::outReligion(output, religion);

	std::stringstream expected;
	expected << "REPLACE_OR_CREATE:lollard = {\n";
	expected << "\ticon = \"gfx/interface/icons/religion_icons/protestant.dds\"\n";
	expected << "\theritage = \"heritage_christian\"\n";
	expected << "\tcolor = { 1 2 3 }\n";
	expected << "\ttaboos = { liquor wine }\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutReligionsTests, BlankReligionGetsPlaceholderIconAndHeritage)
{
	mappers::ReligionDef religion;
	religion.name = "mystery";

	std::stringstream output;
	OUT::outReligion(output, religion);

	EXPECT_THAT(output.str(), testing::HasSubstr("icon = \"gfx/interface/icons/religion_icons/animist.dds\""));
	EXPECT_THAT(output.str(), testing::HasSubstr("heritage = \"heritage_indigenous\""));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("color")));
}

TEST(Output_OutReligionsTests, StaticModifierHasModifierType)
{
	mappers::ReligionDef religion;
	religion.name = "lollard";

	std::stringstream statics;
	OUT::outReligionStaticModifiers(statics, religion);
	std::stringstream types;
	OUT::outReligionModifierTypeDefs(types, religion);

	EXPECT_THAT(statics.str(), testing::HasSubstr("state_lollard_standard_of_living_add = 1"));
	EXPECT_THAT(types.str(), testing::HasSubstr("REPLACE_OR_CREATE:state_lollard_standard_of_living_add = {"));
}
