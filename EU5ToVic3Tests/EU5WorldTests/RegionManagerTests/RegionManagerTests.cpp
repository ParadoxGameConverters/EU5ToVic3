#include "CommonFunctions.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"
#include "gtest/gtest.h"

// This is a collective mapper test for Area, Region, SubContinent and RegionManager.

TEST(Mappers_RegionMapperTests, regionMapperCanBeEnabled)
{
	// We start humble, it's a machine.
	EU5::RegionManager theMapper;

	std::stringstream input;
	theMapper.loadRegions(input);
	EXPECT_FALSE(theMapper.locationIsInRegion("location", "region"));
	EXPECT_FALSE(theMapper.regionNameIsValid("region"));
	EXPECT_FALSE(theMapper.getParentProvinceName("location"));
	EXPECT_FALSE(theMapper.getParentAreaName("location"));
	EXPECT_FALSE(theMapper.getParentRegionName("location"));
	EXPECT_FALSE(theMapper.getParentSubContinentName("location"));
	EXPECT_FALSE(theMapper.getParentContinentName("location"));
}

TEST(Mappers_RegionMapperTests, locationServicesWork)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "wardandi_province"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "southwestern_australia_area"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "australia_region"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "australasia"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "oceania"));

	EXPECT_TRUE(theMapper.locationIsValid("mallee"));
}

TEST(Mappers_RegionMapperTests, locationServicesCorrectlyFail)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "uppland_province"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "svealand_area"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "scandinavian_region"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "western_europe"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "europe"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "nonsense"));
}

TEST(Mappers_RegionMapperTests, locationServicesFailForNonsense)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "nonsense"));
	EXPECT_FALSE(theMapper.locationIsInRegion("nonsense", "europe"));

	EXPECT_FALSE(theMapper.locationIsValid("nonsense"));
}

TEST(Mappers_RegionMapperTests, correctParentLocationsReported)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_EQ("uppland_province", *theMapper.getParentProvinceName("norrtalje"));
	EXPECT_EQ("svealand_area", *theMapper.getParentAreaName("norrtalje"));
	EXPECT_EQ("scandinavian_region", *theMapper.getParentRegionName("norrtalje"));
	EXPECT_EQ("western_europe", *theMapper.getParentSubContinentName("norrtalje"));
	EXPECT_EQ("europe", *theMapper.getParentContinentName("norrtalje"));
	EXPECT_EQ("wardandi_province", *theMapper.getParentProvinceName("nannup"));
	EXPECT_EQ("southwestern_australia_area", *theMapper.getParentAreaName("nannup"));
	EXPECT_EQ("australia_region", *theMapper.getParentRegionName("nannup"));
	EXPECT_EQ("australasia", *theMapper.getParentSubContinentName("nannup"));
	EXPECT_EQ("oceania", *theMapper.getParentContinentName("nannup"));
}

TEST(Mappers_RegionMapperTests, wrongParentLocationsReturnNullopt)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.getParentProvinceName("nonsense"));
	EXPECT_FALSE(theMapper.getParentAreaName("nonsense"));
	EXPECT_FALSE(theMapper.getParentRegionName("nonsense"));
	EXPECT_FALSE(theMapper.getParentSubContinentName("nonsense"));
	EXPECT_FALSE(theMapper.getParentContinentName("nonsense"));
}

TEST(Mappers_RegionMapperTests, locationNameValidationWorks)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.regionNameIsValid("uppland_province"));
	EXPECT_TRUE(theMapper.regionNameIsValid("svealand_area"));
	EXPECT_TRUE(theMapper.regionNameIsValid("scandinavian_region"));
	EXPECT_TRUE(theMapper.regionNameIsValid("western_europe"));
	EXPECT_TRUE(theMapper.regionNameIsValid("europe"));
	EXPECT_FALSE(theMapper.regionNameIsValid("nonsense"));
}

TEST(Mappers_RegionMapperTests, byteOrderMarkDoesNotLeakIntoFirstContinent)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << commonItems::utf8BOM; // definitions.txt ships with one.
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje } } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.regionNameIsValid("europe"));
	EXPECT_EQ("europe", theMapper.getParentContinentName("stockholm"));
}

TEST(Mappers_RegionMapperTests, namingFlagsAreNotMistakenForGeography)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	// definitions.txt puts this flag on regions, areas and provinces, in a province ahead of its locations. We skip it on every level.
	input << "europe = { not_eligible_for_dynamic_country_name = yes western_europe = { not_eligible_for_dynamic_country_name = yes\n";
	input << "\tscandinavian_region = { not_eligible_for_dynamic_country_name = yes finland_area = { not_eligible_for_dynamic_country_name = yes\n";
	input << "\t\ttavastland_province = { not_eligible_for_dynamic_country_name = yes hollola lohja }\n";
	input << "\t\tfinland_province = { abo nystad }\n";
	input << "} } } }\n";
	theMapper.loadRegions(input);

	EXPECT_EQ("tavastland_province", theMapper.getParentProvinceName("hollola"));
	EXPECT_EQ("finland_province", theMapper.getParentProvinceName("abo"));
	EXPECT_EQ("finland_area", theMapper.getParentAreaName("nystad"));
	EXPECT_EQ("europe", theMapper.getParentContinentName("lohja"));
	EXPECT_FALSE(theMapper.locationIsValid("not_eligible_for_dynamic_country_name"));
	EXPECT_FALSE(theMapper.locationIsValid("yes"));
	EXPECT_FALSE(theMapper.regionNameIsValid("not_eligible_for_dynamic_country_name"));
}
