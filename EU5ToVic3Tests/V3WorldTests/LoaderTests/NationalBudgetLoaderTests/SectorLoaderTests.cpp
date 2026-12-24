#include "CountryManager/EU5Country.h"
#include "Loaders/NationalBudgetLoader/SectorLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(V3World_SectorLoaderTests, DefaultsDefaultToDefaults)
{
	std::stringstream input;

	V3::SectorLoader sectorBlueprint;
	sectorBlueprint.loadSector(input);

	V3::Country country;
	country.setSourceCountry(std::make_shared<EU5::Country>());

	EXPECT_DOUBLE_EQ(0, sectorBlueprint.calculateWeight(country));
	EXPECT_TRUE(sectorBlueprint.getBuildings().empty());
}

TEST(V3World_SectorLoaderTests, SectorLoaderCanLoadSector)
{
	std::stringstream input;

	input << "weight = 12\n";
	input << "building_barracks building_fort\n";
	input << "multiply = { value = 0.1 vic3_law = law_quality }\n";
	input << "multiply = { value = 1.5 vic3_law = law_peasant_levy }\n";
	input << "add = { value = 1 is_colony = no }\n";

	V3::SectorLoader sectorBlueprint;
	sectorBlueprint.loadSector(input);

	V3::Country country;
	country.setSourceCountry(std::make_shared<EU5::Country>());
	V3::ProcessedData data;
	data.laws.emplace("law_quality");
	data.laws.emplace("law_peasant_levy");
	country.setProcessedData(data);


	EXPECT_DOUBLE_EQ(7.8, sectorBlueprint.calculateWeight(country));
	EXPECT_THAT(sectorBlueprint.getBuildings(), testing::UnorderedElementsAre("building_barracks", "building_fort"));
}

TEST(V3World_SectorLoaderTests, LandlessPeopleRaiseWeight)
{
	std::stringstream input;
	input << "weight = 10 landless_bonus = 3 building_wheat_farm";
	V3::SectorLoader farming;
	farming.loadSector(input);
	V3::Country country;

	EXPECT_DOUBLE_EQ(10, farming.calculateWeight(country));

	country.setLandlessShare(0.5);
	EXPECT_DOUBLE_EQ(25, farming.calculateWeight(country));
}
