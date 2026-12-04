#include "UnitTypeMapper/UnitTypeMapper.h"
#include "gtest/gtest.h"

namespace
{
mappers::UnitTypeMapper prepMapper()
{
	std::stringstream rules;
	rules << "link = { eu5 = army_light_infantry vic3 = combat_unit_type_skirmish_infantry vic3 = combat_unit_type_line_infantry vic3 = "
				"combat_unit_type_irregular_infantry }\n";
	rules << "link = { eu5 = navy_light_ship eu5 = navy_galley vic3 = ship_type_frigate }\n";
	rules << "link = { eu5 = navy_galley vic3 = ship_type_ship_of_the_line }\n"; // never reached
	rules << "link = { eu5 = army_artillery vic3 = combat_unit_type_unknown }\n";

	std::stringstream vic3Types;
	vic3Types << "combat_unit_type_skirmish_infantry = { group = infantry unlocking_technologies = { general_staff } }\n";
	vic3Types << "combat_unit_type_line_infantry = { unlocking_technologies = { line_infantry } }\n";
	vic3Types << "combat_unit_type_irregular_infantry = { group = infantry }\n";
	vic3Types << "ship_type_frigate = { }\n";
	vic3Types << "ship_type_ship_of_the_line = { unlocking_technologies = { drydocks } }\n";

	mappers::UnitTypeMapper mapper;
	mapper.loadMappingRules(rules);
	mapper.loadVic3UnitTypes(vic3Types);
	return mapper;
}
} // namespace

TEST(Mappers_UnitTypeMapperTests, BestUnlockedTypeIsPicked)
{
	const auto mapper = prepMapper();

	EXPECT_EQ("combat_unit_type_skirmish_infantry", mapper.matchUnitType("army_light_infantry", {"general_staff", "line_infantry"}));
	EXPECT_EQ("combat_unit_type_line_infantry", mapper.matchUnitType("army_light_infantry", {"line_infantry"}));
	EXPECT_EQ("combat_unit_type_irregular_infantry", mapper.matchUnitType("army_light_infantry", {}));
}

TEST(Mappers_UnitTypeMapperTests, FirstLinkForACategoryWins)
{
	const auto mapper = prepMapper();

	EXPECT_EQ("ship_type_frigate", mapper.matchUnitType("navy_galley", {"drydocks"}));
	EXPECT_EQ("ship_type_frigate", mapper.matchUnitType("navy_light_ship", {}));
}

TEST(Mappers_UnitTypeMapperTests, UnmappedCategoriesAndTypesVic3LacksGiveNothing)
{
	const auto mapper = prepMapper();

	EXPECT_FALSE(mapper.matchUnitType("army_auxiliary", {}));
	EXPECT_FALSE(mapper.matchUnitType("army_artillery", {})); // combat_unit_type_unknown isn't a Vic3 type.
}
