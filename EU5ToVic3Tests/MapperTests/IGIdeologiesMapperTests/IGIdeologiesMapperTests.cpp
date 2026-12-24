#include "ClayManager/ClayManager.h"
#include "CountryManager/EU5Country.h"
#include "CultureMapper/CultureMapper.h"
#include "IGIdeologiesMapper/IGIdeologiesMapper.h"
#include "PoliticalManager/Country/Country.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
V3::Country prepCountry(const std::string& eu5Script, const std::string& eu5Religion)
{
	std::stringstream input(eu5Script);
	const auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	eu5Country->setReligion(eu5Religion);
	V3::Country country;
	country.setTag("TAG");
	country.setSourceCountry(eu5Country);
	return country;
}
} // namespace

TEST(Mappers_IGIdeologiesMapperTests, IdeologiesFollowEU5GovernmentsReligionsAndPolicies)
{
	std::stringstream input;
	input << "link = { eu5government = sinicized eu5government = three_departments_system ig_landowners = add:ideology_scholar_paternalistic "
				"ig_landowners = remove:ideology_paternalistic }\n";
	input << "link = { eu5religion = sanjiao ig_devout = add:ideology_confucian }\n";
	input << "link = { eu5gov = republic ig_landowners = add:ideology_republican_paternalistic }\n";
	input << "link = { eu5gov = monarchy eu5government = magna_carta_reform ig_intelligentsia = add:ideology_constitutionalist }\n";
	mappers::IGIdeologiesMapper mapper;
	mapper.loadMappingRules(input);
	const V3::ClayManager clayManager;
	const mappers::CultureMapper cultureMapper;
	const mappers::ReligionMapper religionMapper;

	// The Yuan: sinicized, sanjiao, a monarchy without a magna carta.
	const auto yuan = prepCountry("government = { type = monarchy societal_values = { sinicized_vs_unsinicized = -50 } }", "sanjiao");
	const auto yuanMods = mapper.getIGIdeologyMods(yuan, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(2, yuanMods.size());
	EXPECT_THAT(yuanMods.at("ig_landowners").addedIdeologies, testing::UnorderedElementsAre("ideology_scholar_paternalistic"));
	EXPECT_THAT(yuanMods.at("ig_landowners").removedIdeologies, testing::UnorderedElementsAre("ideology_paternalistic"));
	EXPECT_THAT(yuanMods.at("ig_devout").addedIdeologies, testing::UnorderedElementsAre("ideology_confucian"));

	// England with its magna carta. Both conditions must hold.
	const auto england = prepCountry("government = { type = monarchy implemented_reforms = { { object = magna_carta_reform } } }", "catholic");
	const auto englandMods = mapper.getIGIdeologyMods(england, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, englandMods.size());
	EXPECT_THAT(englandMods.at("ig_intelligentsia").addedIdeologies, testing::UnorderedElementsAre("ideology_constitutionalist"));

	// A republic with that reform is still no monarchy.
	const auto venice = prepCountry("government = { type = republic implemented_reforms = { { object = magna_carta_reform } } }", "catholic");
	const auto veniceMods = mapper.getIGIdeologyMods(venice, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, veniceMods.size());
	EXPECT_TRUE(veniceMods.contains("ig_landowners"));
}

TEST(Mappers_IGIdeologiesMapperTests, IdeologiesFollowVic3Laws)
{
	std::stringstream input;
	input << "link = { law = law_presidential_republic law = law_parliamentary_republic ig_intelligentsia = add:ideology_republican "
				"ig_intelligentsia = remove:ideology_constitutionalist }\n";
	mappers::IGIdeologiesMapper mapper;
	mapper.loadMappingRules(input);
	const V3::ClayManager clayManager;
	const mappers::CultureMapper cultureMapper;
	const mappers::ReligionMapper religionMapper;

	auto venice = prepCountry("government = { type = republic }", "catholic");
	auto data = venice.getProcessedData();
	data.laws = {"law_parliamentary_republic"};
	venice.setProcessedData(data);
	const auto veniceMods = mapper.getIGIdeologyMods(venice, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, veniceMods.size());
	EXPECT_THAT(veniceMods.at("ig_intelligentsia").addedIdeologies, testing::UnorderedElementsAre("ideology_republican"));
	EXPECT_THAT(veniceMods.at("ig_intelligentsia").removedIdeologies, testing::UnorderedElementsAre("ideology_constitutionalist"));

	// A union's junior partner may be a republic in EU5, but is a monarchy in Vic3.
	data.laws = {"law_monarchy"};
	venice.setProcessedData(data);
	EXPECT_TRUE(mapper.getIGIdeologyMods(venice, cultureMapper, religionMapper, clayManager).empty());
}

TEST(Mappers_IGIdeologiesMapperTests, CountriesWithoutEU5SourceAreLeftAlone)
{
	std::stringstream input("link = { ig_landowners = add:ideology_scholar_paternalistic ig_devout = nonsense }");
	mappers::IGIdeologiesMapper mapper;
	mapper.loadMappingRules(input);
	const V3::ClayManager clayManager;
	const mappers::CultureMapper cultureMapper;
	const mappers::ReligionMapper religionMapper;

	EXPECT_TRUE(mapper.getIGIdeologyMods(V3::Country(), cultureMapper, religionMapper, clayManager).empty());
}

TEST(Mappers_IGIdeologiesMapperTests, EmperorsGetTheirOwnIdeologies)
{
	std::stringstream input;
	input << "link = { eoc = yes ig_landowners = add:ideology_scholar_paternalistic }\n";
	input << "link = { hremperor = yes ig_landowners = add:ideology_austrian_hegemony }\n";
	input << "link = { hremperor = no eu5gov = monarchy ig_devout = add:ideology_pious }\n";
	mappers::IGIdeologiesMapper mapper;
	mapper.loadMappingRules(input);
	const V3::ClayManager clayManager;
	const mappers::CultureMapper cultureMapper;
	const mappers::ReligionMapper religionMapper;

	auto bohemia = prepCountry("government = { type = monarchy }", "catholic");
	bohemia.getSourceCountry()->setHREmperor();
	auto yuan = prepCountry("government = { type = theocracy }", "sanjiao");
	yuan.getSourceCountry()->setCelestialEmperor();
	const auto france = prepCountry("government = { type = monarchy }", "catholic");

	const auto bohemiaMods = mapper.getIGIdeologyMods(bohemia, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, bohemiaMods.size());
	EXPECT_THAT(bohemiaMods.at("ig_landowners").addedIdeologies, testing::UnorderedElementsAre("ideology_austrian_hegemony"));
	const auto yuanMods = mapper.getIGIdeologyMods(yuan, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, yuanMods.size());
	EXPECT_THAT(yuanMods.at("ig_landowners").addedIdeologies, testing::UnorderedElementsAre("ideology_scholar_paternalistic"));
	const auto franceMods = mapper.getIGIdeologyMods(france, cultureMapper, religionMapper, clayManager);
	ASSERT_EQ(1, franceMods.size()); // no emperor, but a monarchy.
	EXPECT_TRUE(franceMods.contains("ig_devout"));
}
