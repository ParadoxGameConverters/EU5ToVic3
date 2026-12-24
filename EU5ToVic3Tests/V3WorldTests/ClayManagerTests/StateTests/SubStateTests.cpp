#include "BuildingMapper/BuildingMapper.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/StateModifier.h"
#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureMapper/CultureMapper.h"
#include "EconomyManager/Building/BuildingGroup.h"
#include "Loaders/LawLoader/Law.h"
#include "Loaders/TechLoader/TechLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"
#include <climits>
#include <cmath>
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/vic3installation/game", {});
}

TEST(V3World_SubStateTests, OwnerTagCanBeSetAndRetrieved)
{
	V3::SubState subState;

	EXPECT_FALSE(subState.getOwnerTag());

	const auto owner = std::make_shared<V3::Country>();
	owner->setTag("AAA");
	subState.setOwner(owner);

	EXPECT_EQ("AAA", subState.getOwnerTag());
}

TEST(V3World_SubStateTests, HomeStateNameCanBeSetAndRetrieved)
{
	V3::SubState subState;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	auto name = subState.getHomeStateName();
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Attempted to access the name of a nullptr state from a substate. Returning empty name.)"));
	EXPECT_TRUE(name.empty());

	const auto state = std::make_shared<V3::State>();
	state->setStateName("TEST_NAME");
	subState.setHomeState(state);

	name = subState.getHomeStateName();

	EXPECT_EQ("TEST_NAME", name);
}

TEST(V3World_SubStateTests, SubStateGeneratesNoPopsFromDemographicsOfNobody)
{
	V3::SubState subState;
	V3::Demographic demo; // A culture and religion, but all ratios are 0.
	demo.culture = "cul1";
	demo.religion = "rel1";

	subState.setDemographics({demo});

	subState.generatePops(1000, 200);

	EXPECT_TRUE(subState.getSubStatePops().getPops().empty());
}

TEST(V3World_SubStateTests, SubStateCanGeneratePopsFromDemographics)
{
	V3::SubState subState;
	V3::Demographic demo1;
	demo1.culture = "cul1";
	demo1.religion = "rel1";
	demo1.upperRatio = 0.15; // total ratio sum 0.3
	demo1.middleRatio = 0.075;
	demo1.lowerRatio = 0.075;

	V3::Demographic demo2;
	demo2.culture = "cul2";
	demo2.religion = "rel2";
	demo2.upperRatio = 0.1; // total ratio sum 0.7
	demo2.middleRatio = 0.1;
	demo2.lowerRatio = 0.5;

	subState.setDemographics({demo1, demo2});

	subState.generatePops(1000, 200);

	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(4, pops.size());
	const auto& pop1 = pops[0];
	const auto& pop2 = pops[1];
	const auto& pop3 = pops[2];
	const auto& pop4 = pops[3];

	EXPECT_EQ("cul1", pop1.getCulture());
	EXPECT_EQ("rel1", pop1.getReligion());
	EXPECT_TRUE(pop1.getType().empty());
	EXPECT_EQ(240, pop1.getSize());

	EXPECT_EQ("cul1", pop2.getCulture());
	EXPECT_EQ("rel1", pop2.getReligion());
	EXPECT_EQ("slaves", pop2.getType());
	EXPECT_EQ(60, pop2.getSize());

	EXPECT_EQ("cul2", pop3.getCulture());
	EXPECT_EQ("rel2", pop3.getReligion());
	EXPECT_TRUE(pop3.getType().empty());
	EXPECT_EQ(560, pop3.getSize());

	EXPECT_EQ("cul2", pop4.getCulture());
	EXPECT_EQ("rel2", pop4.getReligion());
	EXPECT_EQ("slaves", pop4.getType());
	EXPECT_EQ(140, pop4.getSize());
}

TEST(V3World_SubStateTests, SubStateCanReturnPrimaryCulture)
{
	V3::SubState subState;
	V3::Demographic demo1;
	demo1.culture = "cul1";
	demo1.religion = "rel1";
	demo1.upperRatio = 0.15;
	demo1.middleRatio = 0.075;
	demo1.lowerRatio = 0.075;

	V3::Demographic demo2;
	demo2.culture = "cul2";
	demo2.religion = "rel2";
	demo2.upperRatio = 0.1;
	demo2.middleRatio = 0.1;
	demo2.lowerRatio = 0.5;

	subState.setDemographics({demo1, demo2});

	subState.generatePops(1000, 0);

	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(2, pops.size());
	const auto& pop1 = pops[0];
	const auto& pop2 = pops[1];

	EXPECT_EQ("cul1", pop1.getCulture());
	EXPECT_EQ(300, pop1.getSize());

	EXPECT_EQ("cul2", pop2.getCulture());
	EXPECT_EQ(700, pop2.getSize()); // <- primary culture

	ASSERT_TRUE(subState.getPrimaryCulture());
	EXPECT_EQ("cul2", *subState.getPrimaryCulture());
}

TEST(V3World_SubStateTests, SubStateGeneratesNoPopsForZeroPopsize)
{
	V3::SubState subState;
	V3::Demographic demo1;
	demo1.culture = "cul1";
	demo1.religion = "rel1";
	demo1.upperRatio = 0.15;
	demo1.middleRatio = 0.075;
	demo1.lowerRatio = 0.075;

	V3::Demographic demo2;
	demo2.culture = "cul2";
	demo2.religion = "rel2";
	demo2.upperRatio = 0.1;
	demo2.middleRatio = 0.1;
	demo2.lowerRatio = 0.5;

	subState.setDemographics({demo1, demo2});

	subState.generatePops(0, 0);

	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(0, pops.size());

	ASSERT_FALSE(subState.getPrimaryCulture());
}

TEST(V3World_SubStateTests, TerrainFrequencyNormalizes)
{
	auto substate = V3::SubState();

	auto p0 = std::make_shared<V3::Province>();
	p0->setName("x112233");
	p0->setTerrain("desert");
	auto p1 = std::make_shared<V3::Province>();
	p1->setName("x445566");
	p1->setTerrain("plains");
	auto p2 = std::make_shared<V3::Province>();
	p2->setName("x778899");
	p2->setTerrain("plains");

	const V3::ProvinceMap provinces{{p0->getName(), p0}, {p1->getName(), p1}, {p2->getName(), p2}};
	substate.setProvinces(provinces);

	EXPECT_DOUBLE_EQ(1.0 / 3, substate.getTerrainFrequency("desert"));
	EXPECT_DOUBLE_EQ(2.0 / 3, substate.getTerrainFrequency("plains"));
}

TEST(V3World_SubStateTests, coastalFlagCountsAsTerrain)
{
	auto substate = V3::SubState();

	auto p0 = std::make_shared<V3::Province>();
	p0->setName("x112233");
	p0->setTerrain("desert");
	p0->setCoastal();
	auto p1 = std::make_shared<V3::Province>();
	p1->setName("x445566");
	p1->setTerrain("plains");
	auto p2 = std::make_shared<V3::Province>();
	p2->setName("x778899");
	p2->setTerrain("plains");

	const V3::ProvinceMap provinces{{p0->getName(), p0}, {p1->getName(), p1}, {p2->getName(), p2}};
	substate.setProvinces(provinces);

	EXPECT_DOUBLE_EQ(0.5 / 3, substate.getTerrainFrequency("desert"));
	EXPECT_DOUBLE_EQ(2.0 / 3, substate.getTerrainFrequency("plains"));
	EXPECT_DOUBLE_EQ(0.5 / 3, substate.getTerrainFrequency("coastal"));
}

TEST(V3World_SubStateTests, InfrastructureCalculationIsolateStateModifieres)
{
	auto country = std::make_shared<V3::Country>();
	auto state = std::make_shared<V3::State>();
	auto substate = V3::SubState();

	substate.setOwner(country);
	substate.setHomeState(state);
	substate.setIncorporated(true);

	std::stringstream input;
	input << "id = 3002\n";
	input << "provinces = { \"x112233\" }\n";
	input << "traits = { \"trait0\" \"trait1\"\n }";

	state->loadState(input);

	std::stringstream modifierInput0;
	modifierInput0 << "\tmodifier = {\n";
	modifierInput0 << "\t\tstate_infrastructure_add = 10\n";
	modifierInput0 << "\t}\n";

	auto modifier0 = std::make_shared<V3::StateModifier>();
	modifier0->loadStateModifier(modifierInput0);
	modifier0->setName("trait0");

	std::stringstream modifierInput1;
	modifierInput1 << "\tmodifier = {\n";
	modifierInput1 << "\t\tstate_infrastructure_mult = -0.2\n";
	modifierInput1 << "\t}\n";

	auto modifier1 = std::make_shared<V3::StateModifier>();
	modifier1->loadStateModifier(modifierInput1);
	modifier1->setName("trait1");

	substate.calculateInfrastructure(V3::StateModifiers{{modifier0->getName(), modifier0}, {modifier1->getName(), modifier1}}, {}, 100000);

	EXPECT_DOUBLE_EQ(10.4, substate.getInfrastructure());
}

TEST(V3World_SubStateTests, InfrastructureCalculationIsolatePopFactor)
{
	// Setup Country
	auto country = std::make_shared<V3::Country>();
	auto state = std::make_shared<V3::State>();

	V3::ProcessedData data;
	data.techs.emplace("tech_1");
	country->setProcessedData(data);

	auto substate0 = V3::SubState();
	auto substate1 = V3::SubState();

	substate0.setOwner(country);
	substate0.setHomeState(state);
	substate0.setIncorporated(true);
	substate1.setOwner(country);
	substate1.setHomeState(state);
	substate1.setIncorporated(true);

	V3::Pop pop0;
	V3::Pop pop1;
	pop0.setSize(10000);
	pop1.setSize(10000000);

	substate0.addPop(pop0);
	substate1.addPop(pop1);


	// Setup Loader
	V3::TechLoader techLoader;
	techLoader.loadTechs(modFS);

	substate0.calculateInfrastructure({}, techLoader.getTechs(), 10000);
	substate1.calculateInfrastructure({}, techLoader.getTechs(), 10000);

	EXPECT_DOUBLE_EQ(3.2, substate0.getInfrastructure());
	EXPECT_DOUBLE_EQ(43, substate1.getInfrastructure());
}


TEST(V3World_SubStateTests, InfrastructureCalculationFactorsFromPrivateVariables)
{
	auto country = std::make_shared<V3::Country>();
	auto state = std::make_shared<V3::State>();
	auto substate = V3::SubState();

	substate.setOwner(country);
	substate.setHomeState(state);
	substate.setIncorporated(true);

	substate.calculateInfrastructure(V3::StateModifiers{}, {}, 100000);
	EXPECT_DOUBLE_EQ(3, substate.getInfrastructure());

	substate.setMarketCapital();
	substate.calculateInfrastructure(V3::StateModifiers{}, {}, 100000);
	EXPECT_DOUBLE_EQ(3.75, substate.getInfrastructure());

	substate.setIncorporated(false);
	substate.calculateInfrastructure(V3::StateModifiers{}, {}, 100000);
	EXPECT_DOUBLE_EQ(3, substate.getInfrastructure());
}


TEST(V3World_SubStateTests, InfrastructureCalculationExcessNegativeModifiersCap)
{
	auto country = std::make_shared<V3::Country>();
	auto state = std::make_shared<V3::State>();
	auto substate = V3::SubState();

	substate.setOwner(country);
	substate.setHomeState(state);

	std::stringstream input;
	input << "id = 3002\n";
	input << "provinces = { \"x112233\" }\n";
	input << "traits = { \"trait0\" \"trait1\"\n }";

	state->loadState(input);

	std::stringstream modifierInput0;
	modifierInput0 << "\tmodifier = {\n";
	modifierInput0 << "\t\tstate_infrastructure_add = -10\n";
	modifierInput0 << "\t}\n";

	auto modifier0 = std::make_shared<V3::StateModifier>();
	modifier0->loadStateModifier(modifierInput0);
	modifier0->setName("trait0");

	std::stringstream modifierInput1;
	modifierInput1 << "\tmodifier = {\n";
	modifierInput1 << "\t\tstate_infrastructure_mult = -1.2\n";
	modifierInput1 << "\t}\n";

	auto modifier1 = std::make_shared<V3::StateModifier>();
	modifier1->loadStateModifier(modifierInput1);
	modifier1->setName("trait1");

	substate.calculateInfrastructure(V3::StateModifiers{{modifier0->getName(), modifier0}, {modifier1->getName(), modifier1}}, {}, 100000);

	EXPECT_DOUBLE_EQ(0.0, substate.getInfrastructure());
}

TEST(V3World_SubStateTests, AddBuilding)
{
	auto substate = V3::SubState();
	V3::Building templateBuilding;
	templateBuilding.setName("port");
	templateBuilding.setLevel(1);

	const auto building1 = std::make_shared<V3::Building>(templateBuilding);
	const auto building2 = std::make_shared<V3::Building>(templateBuilding);

	building2->setLevel(2);

	substate.addBuilding(building1);
	substate.addBuilding(building2);

	EXPECT_EQ("port", substate.getBuildings()[0]->getName());
	EXPECT_EQ(1, substate.getBuildings()[0]->getLevel());
	EXPECT_EQ("port", substate.getBuildings()[1]->getName());
	EXPECT_EQ(2, substate.getBuildings()[1]->getLevel());
}
namespace
{
// A substate in STATE_TEST owned by GAT, whose EU5 source is TAG, a swedish catholic country.
V3::SubState prepSubState(const std::vector<std::pair<V3::SourceProvinceData, double>>& sourceData, const std::string& stateName = "STATE_TEST")
{
	V3::SubState subState;
	const auto state = std::make_shared<V3::State>();
	state->setStateName(stateName);
	subState.setHomeState(state);

	const auto sourceCountry = std::make_shared<EU5::Country>("TAG", 1);
	sourceCountry->setPrimaryCulture("swedish");
	sourceCountry->setReligion("catholic");
	const auto owner = std::make_shared<V3::Country>();
	owner->setTag("GAT");
	owner->setSourceCountry(sourceCountry);
	subState.setOwner(owner);

	subState.setSourceProvinceData(sourceData);
	return subState;
}

V3::SourceProvinceData prepLocation(const std::string& name, const std::vector<EU5::Pop>& pops)
{
	V3::SourceProvinceData data;
	data.name = name;
	data.pops = pops;
	return data;
}

// EU5 knows these cultures and religions. Unless we're given rules, everyone passes through as themselves.
void convertDemographics(V3::SubState& subState, const std::string& cultureRules = {}, const std::string& religionRules = {})
{
	V3::ClayManager clayManager;
	clayManager.initializeVanillaStates(modFS);
	clayManager.initializeSuperRegions(modFS);
	clayManager.loadStatesIntoSuperRegions();

	const commonItems::Color::Factory colorFactory;
	EU5::CultureLoader cultureLoader;
	std::stringstream cultures;
	cultures << "swedish = {} finnish = {} danish = {} castilian = {} yoruba = {} lenape = {}";
	cultureLoader.loadCultures(cultures, colorFactory);
	EU5::ReligionLoader religionLoader;
	std::stringstream religions("catholic = {} lutheran = {} yoruba_religion = {}");
	religionLoader.loadReligions(religions, colorFactory);

	mappers::CultureMapper cultureMapper;
	std::stringstream cultureRuleStream(cultureRules);
	cultureMapper.loadMappingRules(cultureRuleStream);
	cultureMapper.loadColonialRules("TestFiles/configurables/colonial_regions.txt");
	cultureMapper.expandCulturalMappings(clayManager, cultureLoader, religionLoader);
	// Lenape live in STATE_TEST_1, castilians in STATE_TEST_4, and yorubans nowhere we know of.
	std::stringstream templates("old_boston = { culture = lenape } old_toledo = { culture = castilian }");
	cultureLoader.loadNativeCultures(templates);
	std::stringstream mappings("0.0.0 = { link = { eu5 = old_boston vic3 = x112233 } link = { eu5 = old_toledo vic3 = x345678 } }");
	mappers::ProvinceMapper provinceMapper;
	provinceMapper.loadProvinceMappings(mappings);
	cultureMapper.catalogueNativeCultures(cultureLoader, provinceMapper, clayManager);
	mappers::ReligionMapper religionMapper;
	std::stringstream religionRuleStream(religionRules);
	religionMapper.loadMappingRules(religionRuleStream);
	religionMapper.expandReligionMappings(religionLoader.getAllReligions());

	subState.convertDemographics(clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader, "default_culture", "default_religion");
}
} // namespace

TEST(V3World_SubStateTests, SubStateCanConvertDemographicsFromEU5Pops)
{
	auto location1 = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "catholic", 9), EU5::Pop("burghers", "finnish", "catholic", 1)});
	auto location2 = prepLocation("uppsala", {EU5::Pop("peasants", "swedish", "catholic", 5)});
	auto subState = prepSubState({std::pair(location1, 0.6), std::pair(location2, 0.4)});

	convertDemographics(subState);

	// Source pops are kept as they are, only sterilized (and mapped, but nothing maps here).
	ASSERT_EQ(3, subState.getSourcePops().size());

	// Demographics merge same culture/religion and carry absolute sizes in all three ratios.
	ASSERT_EQ(2, subState.getDemographics().size());
	const auto& demo1 = subState.getDemographics()[0];
	const auto& demo2 = subState.getDemographics()[1];
	EXPECT_EQ("finnish", demo1.culture);
	EXPECT_EQ("catholic", demo1.religion);
	EXPECT_DOUBLE_EQ(1, demo1.upperRatio);
	EXPECT_DOUBLE_EQ(1, demo1.middleRatio);
	EXPECT_DOUBLE_EQ(1, demo1.lowerRatio);
	EXPECT_EQ("swedish", demo2.culture);
	EXPECT_EQ("catholic", demo2.religion);
	EXPECT_DOUBLE_EQ(14, demo2.lowerRatio);
}

TEST(V3World_SubStateTests, SourcePopsAreGeneratedInThousandsAndMerged)
{
	auto location1 = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "catholic", 9), EU5::Pop("burghers", "swedish", "catholic", 1)});
	auto location2 = prepLocation("uppsala", {EU5::Pop("peasants", "finnish", "catholic", 2.5)});
	auto subState = prepSubState({std::pair(location1, 0.5), std::pair(location2, 0.5)});
	convertDemographics(subState);

	subState.generatePopsFromSource(1.0);

	// peasants and burghers are both blank-typed in Vic3, so swedish catholics merge into a single pop.
	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(2, pops.size());
	EXPECT_EQ(V3::Pop("finnish", "catholic", "", 0), pops[0]);
	EXPECT_EQ(2500, pops[0].getSize());
	EXPECT_EQ(V3::Pop("swedish", "catholic", "", 0), pops[1]);
	EXPECT_EQ(10000, pops[1].getSize());
}

TEST(V3World_SubStateTests, SourcePopsHonorPopulationMultiplier)
{
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "catholic", 2)});
	auto subState = prepSubState({std::pair(location, 1)});
	convertDemographics(subState);

	subState.generatePopsFromSource(0.5);

	ASSERT_EQ(1, subState.getSubStatePops().getPops().size());
	EXPECT_EQ(1000, subState.getSubStatePops().getPopCount()); // 2 * 1000 * 0.5
}

TEST(V3World_SubStateTests, SlavesRemainSlavesEverybodyElseGetsBlankType)
{
	auto location = prepLocation("havana",
		 {EU5::Pop("slaves", "yoruba", "yoruba_religion", 2),
			  EU5::Pop("peasants", "yoruba", "yoruba_religion", 1),
			  EU5::Pop("nobles", "castilian", "catholic", 1)});
	auto subState = prepSubState({std::pair(location, 1)});
	convertDemographics(subState);

	subState.generatePopsFromSource(1.0);

	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(3, pops.size());
	EXPECT_EQ(V3::Pop("castilian", "catholic", "", 0), pops[0]);
	EXPECT_EQ(V3::Pop("yoruba", "yoruba_religion", "", 0), pops[1]);
	EXPECT_EQ(1000, pops[1].getSize());
	EXPECT_EQ(V3::Pop("yoruba", "yoruba_religion", "slaves", 0), pops[2]);
	EXPECT_EQ(2000, pops[2].getSize());
	EXPECT_EQ(2000, subState.getSubStatePops().getSlavePopCount());
}

TEST(V3World_SubStateTests, TinySourcePopsDontMakeTheCut)
{
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "catholic", 0.0001)}); // a tenth of a person.
	auto subState = prepSubState({std::pair(location, 1)});
	convertDemographics(subState);

	subState.generatePopsFromSource(1.0);

	EXPECT_TRUE(subState.getSubStatePops().getPops().empty());
}

TEST(V3World_SubStateTests, GarbageCultureFallsBackToLocationDominantCulture)
{
	auto location = prepLocation("stockholm",
		 {EU5::Pop("peasants", "swedish", "catholic", 9), EU5::Pop("peasants", "finnish", "catholic", 2), EU5::Pop("burghers", "", "catholic", 1)});
	auto subState = prepSubState({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid culture "", substituting swedish.)"));
	ASSERT_EQ(3, subState.getSourcePops().size());
	EXPECT_EQ("swedish", subState.getSourcePops()[2].getCulture());
	EXPECT_EQ("catholic", subState.getSourcePops()[2].getReligion());
}

TEST(V3World_SubStateTests, GarbageReligionFallsBackToLocationDominantReligion)
{
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "lutheran", 9), EU5::Pop("burghers", "swedish", "none", 1)});
	auto subState = prepSubState({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid religion "none", substituting lutheran.)"));
	EXPECT_EQ("lutheran", subState.getSourcePops()[1].getReligion());
}

TEST(V3World_SubStateTests, GarbageDemographicsFallBackToOwnerWhenLocationIsAllGarbage)
{
	// Removed mod culture with a space in it, and a religion that is a block of junk.
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "mod culture", "{junk}", 3)});
	auto subState = prepSubState({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid culture "mod culture", substituting swedish.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid religion "{junk}", substituting catholic.)"));
	EXPECT_EQ(1, subState.getDemographicFixes().invalidCultures);
	EXPECT_EQ(1, subState.getDemographicFixes().invalidReligions);
	ASSERT_EQ(1, subState.getSourcePops().size());
	EXPECT_EQ("swedish", subState.getSourcePops()[0].getCulture()); // owner's
	EXPECT_EQ("catholic", subState.getSourcePops()[0].getReligion());
}

TEST(V3World_SubStateTests, GarbageDemographicsFallBackToDefaultWithoutOwnerInfo)
{
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "", "", 3)});
	V3::SubState subState;
	const auto state = std::make_shared<V3::State>();
	state->setStateName("STATE_TEST");
	subState.setHomeState(state);
	const auto owner = std::make_shared<V3::Country>(); // owner without an EU5 source.
	owner->setTag("GAT");
	subState.setOwner(owner);
	subState.setSourceProvinceData({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid culture "", substituting default_culture.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a pop with invalid religion "", substituting default_religion.)"));
	ASSERT_EQ(1, subState.getSourcePops().size());
	EXPECT_EQ("default_culture", subState.getSourcePops()[0].getCulture());
	EXPECT_EQ("default_religion", subState.getSourcePops()[0].getReligion());
}

TEST(V3World_SubStateTests, NegativeAndNaNPopsAreDropped)
{
	auto location = prepLocation("stockholm",
		 {EU5::Pop("peasants", "swedish", "catholic", 3),
			  EU5::Pop("peasants", "danish", "catholic", -2),
			  EU5::Pop("peasants", "finnish", "catholic", std::nan(""))});
	auto subState = prepSubState({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a danish/catholic pop of size -2. Dropping it.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Location stockholm has a finnish/catholic pop of size)"));
	EXPECT_EQ(2, subState.getDemographicFixes().brokenSizes);
	ASSERT_EQ(1, subState.getSourcePops().size());
	EXPECT_EQ("swedish", subState.getSourcePops()[0].getCulture());
}

TEST(V3World_SubStateTests, AbsurdlyLargePopsAreDroppedInsteadOfOverflowing)
{
	auto location = prepLocation("stockholm",
		 {EU5::Pop("peasants", "swedish", "catholic", 3),
			  EU5::Pop("peasants", "danish", "catholic", 1e12)}); // A trillion thousand danes. Finite, positive, and garbage.
	auto subState = prepSubState({std::pair(location, 1)});
	convertDemographics(subState);

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	EXPECT_EQ(1, subState.generatePopsFromSource(1.0));
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([DEBUG]     Substate in STATE_TEST has a danish/catholic pop of)"));
	const auto& pops = subState.getSubStatePops().getPops();
	ASSERT_EQ(1, pops.size());
	EXPECT_EQ(V3::Pop("swedish", "catholic", "", 3000), pops[0]);
}

TEST(V3World_SubStateTests, DemographicsAreMappedIntoVic3CulturesAndReligions)
{
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "swedish", "lutheran", 9), EU5::Pop("burghers", "finnish", "catholic", 1)});
	auto subState = prepSubState({std::pair(location, 1)});

	convertDemographics(subState, "link = { vic3 = vic3_swedish eu5 = swedish }", "link = { vic3 = protestant eu5 = lutheran }");

	ASSERT_EQ(2, subState.getSourcePops().size());
	EXPECT_EQ("vic3_swedish", subState.getSourcePops()[0].getCulture());
	EXPECT_EQ("protestant", subState.getSourcePops()[0].getReligion());
	EXPECT_EQ("finnish", subState.getSourcePops()[1].getCulture()); // unmapped, passes through
	EXPECT_EQ("catholic", subState.getSourcePops()[1].getReligion());

	ASSERT_EQ(2, subState.getDemographics().size());
	EXPECT_EQ("finnish", subState.getDemographics()[0].culture);
	EXPECT_EQ("vic3_swedish", subState.getDemographics()[1].culture);
	EXPECT_EQ("protestant", subState.getDemographics()[1].religion);
}

TEST(V3World_SubStateTests, CulturesAndReligionsEU5DoesNotKnowFallBackToDefaults)
{
	// Well-formed, but nothing EU5 ever heard of. A removed mod, likely.
	auto location = prepLocation("stockholm", {EU5::Pop("peasants", "atlantean", "poseidonism", 3)});
	auto subState = prepSubState({std::pair(location, 1)});

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	convertDemographics(subState);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(),
		 testing::HasSubstr(R"([DEBUG]     Substate in STATE_TEST has a pop with unknown EU5 culture atlantean, substituting default_culture.)"));
	EXPECT_THAT(log.str(),
		 testing::HasSubstr(R"([DEBUG]     Substate in STATE_TEST has a pop with unknown EU5 religion poseidonism, substituting default_religion.)"));
	EXPECT_EQ(1, subState.getDemographicFixes().unknownCultures);
	EXPECT_EQ(1, subState.getDemographicFixes().unknownReligions);
	ASSERT_EQ(1, subState.getSourcePops().size());
	EXPECT_EQ("default_culture", subState.getSourcePops()[0].getCulture());
	EXPECT_EQ("default_religion", subState.getSourcePops()[0].getReligion());
}

TEST(V3World_SubStateTests, NewcomersInColoniesBecomeNeoCultures)
{
	// STATE_TEST_1 is in region_a, which is usa_north_colony. Lenape are at home there, castilians and yorubans came from afar.
	auto location = prepLocation("boston",
		 {EU5::Pop("peasants", "castilian", "catholic", 3), EU5::Pop("slaves", "yoruba", "yoruba_religion", 1), EU5::Pop("peasants", "lenape", "catholic", 2)});
	auto subState = prepSubState({std::pair(location, 1)}, "STATE_TEST_1");

	convertDemographics(subState);

	ASSERT_EQ(3, subState.getSourcePops().size());
	EXPECT_EQ("neo-usa_north_colony-castilian", subState.getSourcePops()[0].getCulture()); // no groups, so castilians are their own group
	EXPECT_EQ("neo-usa_north_colony-yoruba", subState.getSourcePops()[1].getCulture());
	EXPECT_EQ("lenape", subState.getSourcePops()[2].getCulture());
}

TEST(V3World_SubStateTests, WorkforceCapsBuildingCapacity)
{
	V3::SubState subState;
	subState.setWorkforceCap(3500);
	V3::Building factory;
	factory.setWorkersPerLevel(1000);
	V3::Building robots; // employs nobody, so people never cap it.

	EXPECT_EQ(3, subState.getBuildingCapacity(factory, {}, {}, {}, {}));
	EXPECT_EQ(INT_MAX, subState.getBuildingCapacity(robots, {}, {}, {}, {}));

	subState.addEmployment(1000);
	factory.setLevel(1); // levels we already have don't count against what's left.
	EXPECT_EQ(3, subState.getBuildingCapacity(factory, {}, {}, {}, {}));
	EXPECT_DOUBLE_EQ(2500, subState.getAvailableWorkforce());

	subState.addEmployment(9000); // somebody overdid it. We don't go negative, we just stop.
	EXPECT_DOUBLE_EQ(0, subState.getAvailableWorkforce());
	EXPECT_EQ(1, subState.getBuildingCapacity(factory, {}, {}, {}, {}));
}

TEST(V3World_SubStateTests, ResourceBuildingsStopAtTheStateCap)
{
	// Home Counties can hold 6 logging camps, however many we already built.
	auto homeState = std::make_shared<V3::State>();
	std::stringstream stateInput("arable_land = 40 arable_resources = { building_rye_farm } capped_resources = { building_logging_camp = 6 }");
	homeState->loadState(stateInput);
	V3::SubState subState;
	subState.setHomeState(homeState);
	subState.setOwner(std::make_shared<V3::Country>());
	subState.setCPBudget(1000);
	subState.setResource("building_logging_camp", 6);
	subState.setResource("bg_agriculture", 1);

	auto loggingGroup = std::make_shared<V3::BuildingGroup>();
	std::stringstream groupInput("capped_by_resources = yes");
	loggingGroup->loadBuildingGroup(groupInput);
	loggingGroup->setName("bg_logging");
	V3::BuildingGroups buildingGroups;
	buildingGroups.addBuildingGroup(loggingGroup);

	const std::map<std::string, int> costTiers{{"construction_cost_low", 50}};
	auto loggingCamp = std::make_shared<V3::Building>();
	std::stringstream buildingInput("building_group = bg_logging required_construction = construction_cost_low");
	loggingCamp->loadBuilding(buildingInput, costTiers);
	loggingCamp->setName("building_logging_camp");
	loggingCamp->setLevel(5);
	subState.addBuilding(loggingCamp);

	EXPECT_TRUE(subState.hasValidBuildings(buildingGroups, {}, {}, {})); // one more fits
	loggingCamp->setLevel(6);
	EXPECT_FALSE(subState.hasValidBuildings(buildingGroups, {}, {}, {})); // and that's it
}

TEST(V3World_SubStateTests, GovernmentCappedBuildingsStopAtTheCap)
{
	// Our laws allow 10 construction sectors per state, however many we already built.
	V3::Law law;
	law.maxBuildingLevels.emplace("building_construction_sector", 10);
	const std::map<std::string, V3::Law> lawsMap{{"law_command_economy", law}};
	const auto country = std::make_shared<V3::Country>();
	country->addLaw("law_command_economy");

	V3::SubState subState;
	subState.setHomeState(std::make_shared<V3::State>());
	subState.setOwner(country);
	subState.setCPBudget(10000);

	const std::map<std::string, int> costTiers{{"construction_cost_low", 50}};
	auto sector = std::make_shared<V3::Building>();
	std::stringstream buildingInput("building_group = bg_construction required_construction = construction_cost_low has_max_level = yes");
	sector->loadBuilding(buildingInput, costTiers);
	sector->setName("building_construction_sector");
	sector->setLevel(9);
	subState.addBuilding(sector);

	auto constructionGroup = std::make_shared<V3::BuildingGroup>();
	constructionGroup->setName("bg_construction");
	V3::BuildingGroups buildingGroups;
	buildingGroups.addBuildingGroup(constructionGroup);

	EXPECT_TRUE(subState.hasValidBuildings(buildingGroups, lawsMap, {}, {})); // one more fits
	sector->setLevel(10);
	EXPECT_FALSE(subState.hasValidBuildings(buildingGroups, lawsMap, {}, {})); // and that's it
	sector->setLevel(24);
	EXPECT_FALSE(subState.hasValidBuildings(buildingGroups, lawsMap, {}, {})); // already overbuilt, nothing more
}

TEST(V3World_SubStateTests, TreasuryCapsGovernmentFundedCapacity)
{
	const auto country = std::make_shared<V3::Country>();
	country->setTreasuryHeadroom(130);
	V3::SubState subState;
	subState.setOwner(country);
	V3::Building barracks;
	barracks.setUpkeepPerLevel(60); // GBP a week, every week.

	EXPECT_EQ(2, subState.getBuildingCapacity(barracks, {}, {}, {}, {}));

	country->spendTreasury(150);
	EXPECT_EQ(0, subState.getBuildingCapacity(barracks, {}, {}, {}, {}));
}

TEST(V3World_SubStateTests, TotalDevSumsEU5DevelopmentAndIgnoresGarbage)
{
	V3::SourceProvinceData good;
	good.development = 10.5;
	V3::SourceProvinceData broken;
	broken.development = std::nan("");
	V3::SourceProvinceData negative;
	negative.development = -5;

	V3::SubState subState;
	subState.setSourceProvinceData({{good, 0.5}, {broken, 0.3}, {negative, 0.2}, {good, 0.1}});

	EXPECT_DOUBLE_EQ(21, subState.getTotalDev());
}

TEST(V3World_SubStateTests, EU5BuildingsAndCitiesNudgeBuildingWeights)
{
	// bg_light_industry is urban by its parent.
	std::stringstream manufacturingInput;
	manufacturingInput << "category = urban";
	const auto manufacturing = std::make_shared<V3::BuildingGroup>();
	manufacturing->loadBuildingGroup(manufacturingInput);
	manufacturing->setName("bg_manufacturing");
	std::stringstream lightInput;
	lightInput << "parent_group = bg_manufacturing";
	const auto light = std::make_shared<V3::BuildingGroup>();
	light->loadBuildingGroup(lightInput);
	light->setName("bg_light_industry");
	V3::BuildingGroups buildingGroups;
	buildingGroups.addBuildingGroup(manufacturing);
	buildingGroups.addBuildingGroup(light);

	std::stringstream mapperInput;
	mapperInput << "link = { eu5 = brewery vic3 = { building_food_industry } }";
	mappers::BuildingMapper buildingMapper;
	buildingMapper.loadBuildingMappings(mapperInput);

	std::stringstream buildingInput;
	buildingInput << "building_group = bg_light_industry";
	V3::Building foodIndustry;
	foodIndustry.loadBuilding(buildingInput, {});
	foodIndustry.setName("building_food_industry");

	const auto country = std::make_shared<V3::Country>();
	V3::ProcessedData data;
	data.civLevel = 50; // industrial enough for urban buildings.
	country->setProcessedData(data);

	auto makeSubState = [&country](const V3::SourceProvinceData& source) {
		const auto subState = std::make_shared<V3::SubState>(std::make_shared<V3::State>(), V3::ProvinceMap{});
		subState->setOwner(country);
		subState->setCPBudget(1000);
		subState->setSourceProvinceData({{source, 1.0}});
		return subState;
	};
	const auto village = makeSubState(V3::SourceProvinceData{});
	V3::SourceProvinceData breweryTown;
	breweryTown.buildingLevels = {{"brewery", 2}, {"temple", 3}}; // the temple maps to nothing.
	breweryTown.rank = "city";
	const auto city = makeSubState(breweryTown);

	// No arable land means everything non-farming weighs 10x for overpopulation, equally in both.
	EXPECT_DOUBLE_EQ(10, village->calcBuildingWeight(foodIndustry, buildingGroups, {}, buildingMapper, {}, {}, {}, 0.5));
	// 2 brewery levels at 0.1 each, and 0.1 for a city.
	EXPECT_DOUBLE_EQ(13, city->calcBuildingWeight(foodIndustry, buildingGroups, {}, buildingMapper, {}, {}, {}, 0.5));
}

TEST(V3World_SubStateTests, TreatyPortIsNoStateType)
{
	V3::SubState subState;
	subState.setSubStateTypes({"unincorporated", "treaty_port"});

	EXPECT_THAT(subState.getSubStateTypes(), testing::ElementsAre("unincorporated"));
	EXPECT_FALSE(subState.isTreatyPort());

	subState.setTreatyPort();

	EXPECT_THAT(subState.getSubStateTypes(), testing::ElementsAre("unincorporated"));
	EXPECT_TRUE(subState.isTreatyPort());
}
