#include "CultureLoader/CultureLoader.h"
#include "CultureManager/CultureManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::CultureManager prepCultures()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={ name=dakelh_culture size=3.392 culture_definition=dakelh_culture color=rgb { 68 252 27 } language=nadene_language }\n";
	input << "\t1851={\n";
	input << "\t\tname=swedish\n";
	input << "\t\tsize=542.43356\n";
	input << "\t\tcultural_influence=12.52549\n";
	input << "\t\tculture_definition=swedish\n";
	input << "\t\tcolor=rgb { 0 104 165 }\n";
	input << "\t\tuse_patronym=yes\n";
	input << "\t\tlanguage=swedish_dialect\n";
	input << "\t\topinion_sparse={ 1854=positive 1853=enemy }\n";
	input << "\t}\n";
	input << "\t1900={ name=gothic_revival culture_definition=swedish language=swedish_dialect }\n";	// a runtime culture off a vanilla template.
	input << "\t1901={ culture_definition=norwegian }\n";																// nameless, but has a definition.
	input << "\t1902={ size=4 }\n";																							// nothing to call it by.
	input << "\t1903=none\n";																									// deleted.
	input << "\t1904={ name=modded culture_definition=gone_with_the_mod language=swedish_dialect }\n"; // from a mod that's gone.
	input << "}\n";

	EU5::CultureManager cultureManager;
	cultureManager.loadCultures(input);
	return cultureManager;
}
} // namespace

TEST(EU5World_SaveCultureTests, primitivesDefaultToBlank)
{
	const EU5::SaveCulture culture;

	EXPECT_EQ(0, culture.getID());
	EXPECT_TRUE(culture.getName().empty());
	EXPECT_TRUE(culture.getDefinition().empty());
	EXPECT_TRUE(culture.getLanguage().empty());
	EXPECT_FALSE(culture.getColor());
	EXPECT_DOUBLE_EQ(0, culture.getSize());
	EXPECT_FALSE(culture.isFromMissingMod());
}

TEST(EU5World_CultureManagerTests, culturesCanBeLoaded)
{
	const auto cultureManager = prepCultures();

	EXPECT_EQ(5, cultureManager.getCultures().size());
	const auto& swedish = cultureManager.getCulture(1851);
	ASSERT_NE(nullptr, swedish);
	EXPECT_EQ(1851, swedish->getID());
	EXPECT_EQ("swedish", swedish->getName());
	EXPECT_EQ("swedish", swedish->getDefinition());
	EXPECT_EQ("swedish_dialect", swedish->getLanguage());
	EXPECT_EQ(commonItems::Color(std::array{0, 104, 165}), *swedish->getColor());
	EXPECT_NEAR(542.43356, swedish->getSize(), 0.00001);
	EXPECT_EQ("dakelh_culture", *cultureManager.getCultureName(0)); // 0 is a culture too.
}

TEST(EU5World_CultureManagerTests, namelessCulturesUseTheirDefinitionOrAreDropped)
{
	const auto cultureManager = prepCultures();

	EXPECT_EQ("norwegian", *cultureManager.getCultureName(1901));
	EXPECT_FALSE(cultureManager.getCultureName(1902));
	EXPECT_FALSE(cultureManager.getCultureName(1903));
	EXPECT_FALSE(cultureManager.getCultureName(42));
}

TEST(EU5World_CultureManagerTests, culturesStemmingFromNothingKnownComeFromMissingMods)
{
	const auto cultureManager = prepCultures();
	std::stringstream input;
	input << "swedish = { language = swedish_dialect }\n";
	input << "norwegian = { language = norwegian_dialect }\n";
	input << "dakelh_culture = { language = nadene_language }\n";
	EU5::CultureLoader cultureLoader;
	cultureLoader.loadCultures(input, commonItems::Color::Factory());

	cultureManager.flagCulturesFromMissingMods(cultureLoader);

	EXPECT_FALSE(cultureManager.getCulture(1851)->isFromMissingMod());
	EXPECT_FALSE(cultureManager.getCulture(1900)->isFromMissingMod()); // runtime, but stems from swedish.
	EXPECT_TRUE(cultureManager.getCulture(1904)->isFromMissingMod());
}
