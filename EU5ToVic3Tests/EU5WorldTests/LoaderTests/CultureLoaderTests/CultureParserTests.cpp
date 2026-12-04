#include "CultureLoader/CultureParser.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::ElementsAre;
using testing::UnorderedElementsAre;

namespace
{
commonItems::Color::Factory prepColorFactory()
{
	commonItems::Color::Factory colorFactory;
	colorFactory.addNamedColor("map_french", commonItems::Color(std::array{20, 50, 210}));
	return colorFactory;
}
} // namespace

TEST(EU5World_CultureParserTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::CultureParser culture(input, prepColorFactory());

	EXPECT_TRUE(culture.getLanguage().empty());
	EXPECT_FALSE(culture.getColor());
	EXPECT_TRUE(culture.getTags().empty());
	EXPECT_TRUE(culture.getCultureGroups().empty());
}

TEST(EU5World_CultureParserTests, cultureCanBeLoaded)
{
	std::stringstream input;
	input << "language = francien_dialect\n";
	input << "color = map_french\n";
	input << "tags = { french_gfx european_gfx }\n";
	input << "opinions = { english = enemy }\n";
	input << "culture_groups = {\n";
	input << "\tfrench_group\n";
	input << "\tlatin_group\n";
	input << "}\n";
	const EU5::CultureParser culture(input, prepColorFactory());

	EXPECT_EQ("francien_dialect", culture.getLanguage());
	ASSERT_TRUE(culture.getColor());
	EXPECT_EQ("= rgb { 20 50 210 }", culture.getColor()->outputRgb());
	EXPECT_THAT(culture.getTags(), UnorderedElementsAre("french_gfx", "european_gfx"));
	EXPECT_THAT(culture.getCultureGroups(), ElementsAre("french_group", "latin_group"));
}

TEST(EU5World_CultureParserTests, cultureGroupsKeepOrderAndDropDuplicates)
{
	std::stringstream input;
	input << "culture_groups = { polish_group slavic_group polish_group }\n";
	input << "culture_groups = { slavic_group west_slavic_group }\n"; // Repeated blocks add up.
	const EU5::CultureParser culture(input, prepColorFactory());

	EXPECT_THAT(culture.getCultureGroups(), ElementsAre("polish_group", "slavic_group", "west_slavic_group"));
}

TEST(EU5World_CultureParserTests, unknownColorIsDroppedWithWarning)
{
	std::stringstream input;
	input << "color = map_nonexistent\n";
	input << "language = french_language\n"; // We carry on after the broken color.

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const EU5::CultureParser culture(input, prepColorFactory());
	std::cout.rdbuf(coutBuffer);

	EXPECT_FALSE(culture.getColor());
	EXPECT_EQ("french_language", culture.getLanguage());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Culture color is broken: map_nonexistent was not a cached color"));
}
