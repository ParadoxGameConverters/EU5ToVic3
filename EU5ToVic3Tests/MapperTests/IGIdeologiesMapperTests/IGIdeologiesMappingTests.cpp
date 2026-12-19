#include "ClayManager/ClayManager.h"
#include "CountryManager/EU5Country.h"
#include "CultureMapper/CultureMapper.h"
#include "IGIdeologiesMapper/IGIdeologiesMapping.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});

V3::Country prepCountry(const std::string& eu5Script = {})
{
	std::stringstream input(eu5Script);
	V3::Country country;
	country.setTag("TAG");
	country.setSourceCountry(std::make_shared<EU5::Country>(input, 1));
	return country;
}

// Whether the mapping applies to the country: it only ever adds an ideology when it does.
bool matches(const std::string& rules,
	 const V3::Country& country,
	 const mappers::CultureMapper& cultureMapper = {},
	 const mappers::ReligionMapper& religionMapper = {},
	 const V3::ClayManager& clayManager = {})
{
	std::stringstream input(rules + " ig_landowners = add:ideology_test");
	const mappers::IGIdeologiesMapping mapping(input);
	return !mapping.alterIdeologyMods({}, country, cultureMapper, religionMapper, clayManager).empty();
}

mappers::CultureMapper prepCultureMapper()
{
	mappers::CultureMapper cultureMapper;
	mappers::CultureDef first;
	first.heritage = "heritage_1";
	first.language = "language_1";
	first.traditions = {"tradition_1"};
	mappers::CultureDef second;
	second.heritage = "heritage_2";
	second.language = "language_2";
	second.traditions = {"tradition_2", "tradition_3"};
	cultureMapper.setV3CultureDefinitions({{"culture_1", first}, {"culture_2", second}});
	return cultureMapper;
}

mappers::ReligionMapper prepReligionMapper()
{
	// religion_2 is preset in the test Vic3 installation with heritage religiontrait_2.
	const commonItems::Color::Factory colorFactory;
	EU5::ReligionLoader religionLoader;
	std::stringstream groups("mod_group_1 = {}");
	religionLoader.loadReligionGroups(groups, colorFactory);
	std::stringstream religions("religion_2 = { group = mod_group_1 }");
	religionLoader.loadReligions(religions, colorFactory);
	mappers::ReligionMapper religionMapper;
	religionMapper.loadMappingRules("TestFiles/configurables/religion_map.txt");
	religionMapper.expandReligionMappings(religionLoader.getAllReligions());
	religionMapper.generateReligionDefinitions(modFS,
		 "TestFiles/configurables/religion_group_map.txt",
		 religionLoader.getAllReligions(),
		 EU5::EU5LocalizationLoader());
	return religionMapper;
}

V3::ClayManager prepClayManager()
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();
	return clayManager;
}
} // namespace

TEST(Mappers_IGIdeologiesMappingTests, CountriesWithoutEU5SourceNeverMatch)
{
	EXPECT_TRUE(matches("", prepCountry()));
	EXPECT_FALSE(matches("", V3::Country()));
}

TEST(Mappers_IGIdeologiesMappingTests, EachKindOfCultureTraitMustBeFoundInSomeCulture)
{
	const auto cultureMapper = prepCultureMapper();
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.cultures = {"culture_1", "culture_2", "undefined_culture"};
	country.setProcessedData(data);

	// Heritage from one culture, language and tradition from the other will do.
	EXPECT_TRUE(matches("heritage = heritage_2 language = language_1 tradition = tradition_3", country, cultureMapper));
	EXPECT_TRUE(matches("heritage = heritage_3 heritage = heritage_1", country, cultureMapper));
	EXPECT_FALSE(matches("heritage = heritage_2 language = language_3", country, cultureMapper));
	EXPECT_FALSE(matches("tradition = tradition_4", country, cultureMapper));
}

TEST(Mappers_IGIdeologiesMappingTests, CulturesWithoutDefinitionsHaveNoTraits)
{
	const auto cultureMapper = prepCultureMapper();
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.cultures = {"undefined_culture"};
	country.setProcessedData(data);

	EXPECT_FALSE(matches("heritage = heritage_1", country, cultureMapper));
}

TEST(Mappers_IGIdeologiesMappingTests, ReligionTraitNeedsADefinedReligion)
{
	const auto religionMapper = prepReligionMapper();
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.religion = "religion_2";
	country.setProcessedData(data);
	auto heathen = prepCountry();
	data.religion = "undefined_religion";
	heathen.setProcessedData(data);

	EXPECT_TRUE(matches("religiontrait = religiontrait_2", country, {}, religionMapper));
	EXPECT_FALSE(matches("religiontrait = religiontrait_9", country, {}, religionMapper));
	EXPECT_FALSE(matches("religiontrait = religiontrait_2", heathen, {}, religionMapper));
}

TEST(Mappers_IGIdeologiesMappingTests, EU5ReligionGovernmentAndElementsMustAllHold)
{
	auto country = prepCountry("government = { type = monarchy implemented_reforms = { { object = magna_carta_reform } } }");
	country.getSourceCountry()->setReligion("catholic");

	EXPECT_TRUE(matches("eu5religion = orthodox eu5religion = catholic", country));
	EXPECT_FALSE(matches("eu5religion = orthodox", country));
	EXPECT_TRUE(matches("eu5gov = monarchy eu5government = magna_carta_reform", country));
	EXPECT_FALSE(matches("eu5gov = republic eu5government = magna_carta_reform", country));
	EXPECT_FALSE(matches("eu5gov = monarchy eu5government = some_other_reform", country));
}

TEST(Mappers_IGIdeologiesMappingTests, ColoniesAndEmperorsCanBeAskedForEitherWay)
{
	auto colony = prepCountry();
	colony.getSourceCountry()->setOverlord("ENG", "colonial_nation");
	auto bohemia = prepCountry();
	bohemia.getSourceCountry()->setHREmperor();

	EXPECT_TRUE(matches("colony = yes", colony));
	EXPECT_FALSE(matches("colony = no", colony));
	EXPECT_TRUE(matches("colony = no hremperor = yes eoc = no", bohemia));
	EXPECT_FALSE(matches("eoc = yes", bohemia));
	EXPECT_FALSE(matches("hremperor = no", bohemia));
}

TEST(Mappers_IGIdeologiesMappingTests, AnyListedCapitalRegionOrLawWillDo)
{
	const auto clayManager = prepClayManager();
	auto country = prepCountry();
	auto data = country.getProcessedData();
	data.capitalStateName = "STATE_TEST_LAND1";
	data.laws = {"law_monarchy"};
	country.setProcessedData(data);

	EXPECT_TRUE(matches("capital = region_c capital = region_a", country, {}, {}, clayManager));
	EXPECT_FALSE(matches("capital = region_c", country, {}, {}, clayManager));
	EXPECT_TRUE(matches("law = law_theocracy law = law_monarchy", country));
	EXPECT_FALSE(matches("law = law_theocracy", country));
}
