#include "CountryManager/CountryName.h"
#include "gtest/gtest.h"

TEST(EU5World_CountryNameTests, plainNameIsTheNameKey)
{
	std::stringstream input;
	input << "= SWE";
	const EU5::CountryName name(input);

	EXPECT_EQ("SWE", name.getNameKey());
	EXPECT_TRUE(name.getAdjectiveKey().empty());
	EXPECT_TRUE(name.getPlayerGivenName().empty());
}

TEST(EU5World_CountryNameTests, blockNameAndAdjectiveAreRead)
{
	std::stringstream input;
	input << "= { name=\"nomlaki_province\" key={ Adjective=\"nomlaki_adj\" } }";
	const EU5::CountryName name(input);

	EXPECT_EQ("nomlaki_province", name.getNameKey());
	EXPECT_EQ("nomlaki_adj", name.getAdjectiveKey());
}

TEST(EU5World_CountryNameTests, overridesBeatWhatTheyOverride)
{
	std::stringstream input;
	input << "= { name=\"nomlaki_province\" override_name=\"POL\" override_adj=\"POL_ADJ\" key={ Adjective=\"nomlaki_adj\" } }";
	const EU5::CountryName name(input);

	EXPECT_EQ("POL", name.getNameKey());
	EXPECT_EQ("POL_ADJ", name.getAdjectiveKey());
}

TEST(EU5World_CountryNameTests, playerGivenNameIsRead)
{
	std::stringstream input;
	input << "= { name=\"nomlaki_province\" override_name=\"POL\" key={ Custom_Name=\"Polish California\" } }";
	const EU5::CountryName name(input);

	EXPECT_EQ("POL", name.getNameKey());
	EXPECT_EQ("Polish California", name.getPlayerGivenName());
}

TEST(EU5World_CountryNameTests, dynastyNameStructuresAreNotOverrides)
{
	std::stringstream input;
	input << "= { name=\"JAP\" override_name={ key=\"game_dynasty_name_struct_notooltip\" variables={ { key=\"NAME\" value={ key=\"Ko\" text=no } } } }";
	input << " override_adj={ key=\"game_dynasty_adj_struct\" } }";
	const EU5::CountryName name(input);

	EXPECT_EQ("JAP", name.getNameKey());
	EXPECT_TRUE(name.getAdjectiveKey().empty());
}
