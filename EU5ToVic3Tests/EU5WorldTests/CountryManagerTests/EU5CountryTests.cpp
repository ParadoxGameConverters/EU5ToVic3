#include "CountryManager/EU5Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CountryTests, primitivesDefaultToBlank)
{
	const EU5::Country country;

	EXPECT_TRUE(country.getTag().empty());
	EXPECT_EQ(0, country.getID());
	EXPECT_TRUE(country.getName("english").empty());
	EXPECT_TRUE(country.getFlags().empty());
	EXPECT_TRUE(country.getReforms().empty());
	EXPECT_TRUE(country.getPrimaryCulture().empty());
	EXPECT_TRUE(country.getReligion().empty());
}

TEST(EU5World_CountryTests, primitivesCanBeSet)
{
	EU5::Country country("SWE", 7);
	country.addFlag("flag1");
	country.addReform("reform1");
	country.setPrimaryCulture("swedish");
	country.setReligion("catholic");

	EXPECT_EQ("SWE", country.getTag());
	EXPECT_EQ(7, country.getID());
	EXPECT_THAT(country.getFlags(), testing::UnorderedElementsAre("flag1"));
	EXPECT_THAT(country.getReforms(), testing::UnorderedElementsAre("reform1"));
	EXPECT_EQ("swedish", country.getPrimaryCulture());
	EXPECT_EQ("catholic", country.getReligion());
}

TEST(EU5World_CountryTests, missingNameLanguagesDefaultToEnglish)
{
	EU5::Country country("SWE", 7);
	country.setLocalizationName("english", "Sweden");
	country.setLocalizationName("german", "Schweden");

	EXPECT_EQ("Schweden", country.getName("german"));
	EXPECT_EQ("Sweden", country.getName("french"));
}
