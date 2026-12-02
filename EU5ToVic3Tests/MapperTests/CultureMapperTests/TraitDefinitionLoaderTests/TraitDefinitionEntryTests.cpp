#include "CultureMapper/TraitDefinitionLoader/TraitDefinitionEntry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Mappers_TraitDefinitionEntryTests, DefaultsDefaultToDefaults)
{
	std::stringstream input;
	const mappers::TraitDefinitionEntry entry(input);

	EXPECT_FALSE(entry.getTraitDef().isHeritage);
	EXPECT_FALSE(entry.getTraitDef().isLanguage);
	EXPECT_FALSE(entry.getTraitDef().isTradition);
}

TEST(Mappers_TraitDefinitionEntryTests, TypeCanBeLoaded)
{
	std::stringstream input;
	input << "type = language\n";
	input << "trait_group = language_group_volta_niger\n";
	const mappers::TraitDefinitionEntry entry(input);

	EXPECT_FALSE(entry.getTraitDef().isHeritage);
	EXPECT_TRUE(entry.getTraitDef().isLanguage);
	EXPECT_FALSE(entry.getTraitDef().isTradition);
}

TEST(Mappers_TraitDefinitionEntryTests, LegacyEntryCanBeLoaded)
{
	std::stringstream input;
	input << "heritage = yes\n";
	input << "language = yes\n";
	input << "tradition = yes\n";
	const mappers::TraitDefinitionEntry entry(input);

	EXPECT_TRUE(entry.getTraitDef().isHeritage);
	EXPECT_TRUE(entry.getTraitDef().isLanguage);
	EXPECT_TRUE(entry.getTraitDef().isTradition);
}

TEST(Mappers_TraitDefinitionEntryTests, UnknownTypeIsNothing)
{
	std::stringstream input;
	input << "type = obsession\n";
	const mappers::TraitDefinitionEntry entry(input);

	EXPECT_FALSE(entry.getTraitDef().isHeritage);
	EXPECT_FALSE(entry.getTraitDef().isLanguage);
	EXPECT_FALSE(entry.getTraitDef().isTradition);
}