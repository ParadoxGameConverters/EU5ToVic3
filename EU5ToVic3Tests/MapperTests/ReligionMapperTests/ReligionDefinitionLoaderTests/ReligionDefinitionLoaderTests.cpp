#include "ReligionMapper/ReligionDefinitionLoader/ReligionDefinitionLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});
}

TEST(Mappers_ReligionDefinitionLoaderTests, religionsCanBeRetrieved)
{
	mappers::ReligionDefinitionLoader loader;
	loader.loadDefinitions(modFS);

	const auto& religion = loader.getReligionDef("religion_1");
	ASSERT_TRUE(religion);

	EXPECT_EQ("religion_1", religion->name);
	EXPECT_EQ("gfx/interface/icons/religion_icons/religion_1.dds", religion->texture);
	EXPECT_EQ("religiontrait", religion->heritage);
	EXPECT_EQ(commonItems::Color(std::array{1, 2, 3}), *religion->color);
	EXPECT_TRUE(religion->taboos.empty());

	EXPECT_THAT(loader.getReligionDef("religion_3")->taboos, testing::UnorderedElementsAre("taboo"));
}

TEST(Mappers_ReligionDefinitionLoaderTests, MismatchReturnsNullopt)
{
	mappers::ReligionDefinitionLoader loader;
	loader.loadDefinitions(modFS);

	const auto& religion = loader.getReligionDef("nonsense");
	ASSERT_FALSE(religion);
}

TEST(Mappers_ReligionDefinitionLoaderTests, GarbageReligionIsIgnored)
{
	mappers::ReligionDefinitionLoader loader;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadDefinitions(modFS);
	std::cout.rdbuf(cout_buffer);

	EXPECT_FALSE(loader.getReligionDef("broken_religion"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Religion definition broken_religion is not a block (none). Ignoring.)"));
	EXPECT_EQ(4, loader.getReligionDefs().size());
}

TEST(Mappers_ReligionDefinitionLoaderTests, ModsCanChangeReligionsWithPrefixes)
{
	mappers::ReligionDefinitionLoader loader;
	std::stringstream input;
	input << "first = { icon = \"first.dds\" heritage = heritage_one taboos = { wine } }\n";
	input << "second = { icon = \"second.dds\" heritage = heritage_one taboos = { wine } }\n";
	input << "INJECT:first = { heritage = heritage_two taboos = { meat } }\n";
	input << "REPLACE:second = { heritage = heritage_two }\n";
	input << "REPLACE_OR_CREATE:third = { heritage = heritage_two }\n";
	loader.loadDefinitions(input);

	EXPECT_EQ(3, loader.getReligionDefs().size());
	const auto& first = loader.getReligionDef("first");
	EXPECT_EQ("first.dds", first->texture);
	EXPECT_EQ("heritage_two", first->heritage);
	EXPECT_THAT(first->taboos, testing::UnorderedElementsAre("wine", "meat"));
	const auto& second = loader.getReligionDef("second");
	EXPECT_TRUE(second->texture.empty());
	EXPECT_EQ("heritage_two", second->heritage);
	EXPECT_TRUE(second->taboos.empty());
	EXPECT_EQ("third", loader.getReligionDef("third")->name);
}
