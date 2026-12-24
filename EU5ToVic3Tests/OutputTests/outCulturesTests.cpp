#include "Output/outCultures/outCultures.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_OutCulturesTests, CultureIsWrittenAsReplaceOrCreate)
{
	mappers::CultureDef culture;
	culture.name = "eu5_culture";
	culture.color = commonItems::Color(std::array{1, 2, 3});
	culture.religion = "catholic";
	culture.language = "language_french";
	culture.heritage = "heritage_french";
	culture.traditions = {"tradition_a", "tradition_b"};
	culture.obsessions = {"tea", "wine"};
	culture.maleCommonFirstNames = {"Jean"};
	culture.nobleLastNames = {"de_Bourbon"};
	culture.ethnicities = {"caucasian"};
	culture.graphics = "european";

	std::stringstream output;
	OUT::outCulture(output, culture);

	std::stringstream expected;
	expected << "REPLACE_OR_CREATE:eu5_culture = {\n";
	expected << "\tcolor = { 1 2 3 }\n";
	expected << "\treligion = \"catholic\"\n";
	expected << "\tlanguage = \"language_french\"\n";
	expected << "\theritage = \"heritage_french\"\n";
	expected << "\ttraditions = { tradition_a tradition_b }\n";
	expected << "\tobsessions = { tea wine }\n";
	expected << "\tmale_common_first_names = { Jean }\n";
	expected << "\tnoble_last_names = { de_Bourbon }\n";
	expected << "\tethnicities = {\n";
	expected << "\t\t1 = caucasian\n";
	expected << "\t}\n";
	expected << "\tgraphics = european\n";
	expected << "}\n\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_OutCulturesTests, BlankCultureWritesOnlyItsName)
{
	mappers::CultureDef culture;
	culture.name = "nothing_known";

	std::stringstream output;
	OUT::outCulture(output, culture);

	EXPECT_EQ("REPLACE_OR_CREATE:nothing_known = {\n}\n\n", output.str());
}

TEST(Output_OutCulturesTests, StaticModifiersAndModifierTypesMatch)
{
	mappers::CultureDef culture;
	culture.name = "eu5_culture";

	std::stringstream statics;
	OUT::outCultureStaticModifiers(statics, culture);
	std::stringstream types;
	OUT::outCultureModifierTypeDefs(types, culture);

	// Every modifier a static uses must have a type definition, or the game complains about each.
	for (const auto& modifier:
		 {"state_eu5_culture_standard_of_living_add", "country_eu5_culture_cultural_acceptance_add", "country_fervor_target_eu5_culture_add"})
	{
		EXPECT_THAT(statics.str(), testing::HasSubstr(std::string(modifier) + " = 1"));
		EXPECT_THAT(types.str(), testing::HasSubstr("REPLACE_OR_CREATE:" + std::string(modifier) + " = {"));
	}
	EXPECT_THAT(statics.str(), testing::HasSubstr("REPLACE_OR_CREATE:eu5_culture_standard_of_living_modifier_positive = {"));
	EXPECT_THAT(statics.str(), testing::HasSubstr("REPLACE_OR_CREATE:eu5_culture_fervor_target_modifier_negative = {"));
}
