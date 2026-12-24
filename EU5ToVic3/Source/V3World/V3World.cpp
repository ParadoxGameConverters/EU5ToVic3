#include "V3World.h"
#include "ClayManager/State/State.h"
#include "CommonFunctions.h"
#include "Configuration.h"
#include "EU5World/World.h"
#include "Log.h"
#include "ModLoader/ModLoader.h"
#include "OSCompatibilityLayer.h"
#include "ProvinceManager/EU5Location.h"
#include <ranges>

V3::World::World(const Configuration& configuration, const EU5::World& sourceWorld):
	 V3Path(configuration.getVic3Path()),
	 configBlock(configuration.configBlock),
	 datingData(sourceWorld.getDatingData())
{
	Mods overrideMods;
	// We use decentralized world mod to fill out wasteland and out-of-scope clay with decentralized tribes.
	overrideMods.emplace_back("Decentralized World", "configurables/decentralized_world/");
	const auto vanillaFS = commonItems::ModFilesystem(V3Path, {});
	const auto dwFS = commonItems::ModFilesystem(V3Path, overrideMods);
	overrideMods.emplace_back("Blankmod", "blankMod/output/");
	const auto allFS = commonItems::ModFilesystem(V3Path, overrideMods);
	overrideMods.clear();
	overrideMods.emplace_back("Blankmod", "blankMod/output/");
	const auto blankModFS = commonItems::ModFilesystem(V3Path, overrideMods);

	loadMappersAndRules(configuration, sourceWorld, vanillaFS, dwFS, allFS, blankModFS);

	Log(LogLevel::Info) << "*** Hello Vicky 3, creating world. ***";
	Log(LogLevel::Progress) << "46 %";
	consolidateWorld(sourceWorld);
	createSubStatesAndCountries(sourceWorld, vanillaFS, dwFS);
	convertPolitics(sourceWorld);
	convertCharactersAndFlags(sourceWorld, allFS);
	fitCountriesToTheWorld(sourceWorld);
	buildEconomy();
	localize();

	Log(LogLevel::Info) << "*** Goodbye, Vicky 3, and godspeed. ***";
}

void V3::World::loadMappersAndRules(const Configuration& configuration,
	 const EU5::World& sourceWorld,
	 const commonItems::ModFilesystem& vanillaFS,
	 const commonItems::ModFilesystem& dwFS,
	 const commonItems::ModFilesystem& allFS,
	 const commonItems::ModFilesystem& blankModFS)
{
	Log(LogLevel::Progress) << "45 %";
	Log(LogLevel::Info) << "* Soaking up the shine *";
	primeLaFabricaDeColor(allFS);
	clayManager.loadAdjacencies("configurables/province_adjacencies.txt");
	clayManager.loadHarbors(dwFS);
	// The game's state regions are blankMod's, with impassable land opened up. Substates split arable land by passable provinces.
	clayManager.initializeVanillaStates(allFS);
	clayManager.loadTerrainsIntoProvinces(dwFS);
	clayManager.initializeSuperRegions(dwFS);
	clayManager.loadStatesIntoSuperRegions();
	provinceMapper.loadProvinceMappings("configurables/province_mappings.txt");
	countryMapper = std::make_shared<mappers::CountryMapper>();
	countryMapper->loadMappingRules("configurables/country_mappings.txt");
	religionMapper.loadMappingRules("configurables/religion_map.txt");
	religionMapper.expandReligionMappings(sourceWorld.getReligionLoader().getAllReligions());
	religionMapper.generateReligionDefinitions(allFS,
		 "configurables/religion_group_map.txt",
		 sourceWorld.getReligionLoader().getAllReligions(),
		 sourceWorld.getLocalizationLoader());
	cultureMapper.loadMappingRules("configurables/culture_map.txt");
	cultureMapper.loadColonialRules("configurables/colonial_regions.txt");
	cultureMapper.loadWesternizationRules("configurables/westernization.txt");
	loadPoliticalRules(allFS);
	popManager.loadMinorityPopRules("configurables/minority_pops.txt");
	cultureMapper.expandCulturalMappings(clayManager, sourceWorld.getCultureLoader(), sourceWorld.getReligionLoader());
	cultureMapper.catalogueNativeCultures(sourceWorld.getCultureLoader(), provinceMapper, clayManager);
	localizationLoader.scrapeLocalizations(dwFS);
	vanillaLocalizationLoader.scrapeLocalizations(blankModFS);
	vanillaLocalizationLoader.registerKeys(*locKeyRegistry); // the game's texts, and blankMod's
	countryMapper->setLocKeyRegistry(locKeyRegistry);
	cultureMapper.setLocKeyRegistry(locKeyRegistry);
	cultureMapper.loadCultureDefinitions(allFS);
	cultureMapper.loadTraitDefinitions(allFS);
	economyManager.loadMappersAndConfigs(allFS);
	definesLoader.loadDefines(allFS);
	unitTypeMapper.loadMappingRules("configurables/unit_map.txt");
	unitTypeMapper.loadVic3UnitTypes(allFS);
	militaryManager.countVanillaForces(vanillaFS);
}

void V3::World::loadPoliticalRules(const commonItems::ModFilesystem& allFS)
{
	politicalManager.loadPopulationSetupMapperRules("configurables/population_setup.txt");
	politicalManager.loadIdeaEffectMapperRules("configurables/idea_effects.txt");
	politicalManager.loadTechSetupMapperRules("configurables/tech_setup.txt");
	politicalManager.loadColonialTagMapperRules("configurables/colonial_tags.txt");
	politicalManager.loadLawMapperRules("configurables/law_map.txt");
	politicalManager.loadLawDefinitions(allFS);
	politicalManager.loadIGIdeologiesMapperRules("configurables/ig_ideologies.txt");
	politicalManager.loadAIStrategies("configurables/ai_strategy_map.txt");
	politicalManager.loadAISecretGoals("configurables/ai_secret_goal_map.txt");
	politicalManager.loadCharacterTraitMapperRules("configurables/character_traits.txt");
	politicalManager.loadDiplomaticMapperRules("configurables/diplomatic_map.txt");
	politicalManager.loadCasusBelliMapperRules("configurables/casus_belli_map.txt");
	politicalManager.loadPowerBlocMapperRules("configurables/power_blocs.txt");
	politicalManager.loadPoliticalDefines("configurables/political_defines.txt");
	politicalManager.loadDiplomaticRules(allFS);
	politicalManager.loadMajorFormables(allFS);
	politicalManager.loadReleasables(allFS);
	politicalManager.loadCountryTierMapperRules("configurables/country_tiers.txt");
	politicalManager.loadSecessionNationMapperRules("configurables/secession_nations.txt");
}

void V3::World::consolidateWorld(const EU5::World& sourceWorld)
{
	// World consolidation: countries holding less than half a state join a neighbor before anything is cut into substates.
	// This reaches back into the EU5 world, which is otherwise done by now: whether a country is a fragment depends on Vic3 states,
	// known only here, while the merge itself is of EU5 countries, so that chunks, substates and country import all see it.
	if (!configBlock.worldConsolidation)
		return;
	Log(LogLevel::Info) << "-> Folding State Fragments Into Their Neighbors";
	std::map<std::string, std::vector<std::string>> locationStates;
	for (const auto& country: sourceWorld.getCountryManager().getCountries() | std::views::values)
		for (const auto& location: country->getLocations())
			for (const auto& province: provinceMapper.getV3Provinces(location->getName()))
				if (const auto& state = clayManager.getProvinceStateName(province); state)
					locationStates[location->getName()].emplace_back(*state);
	std::map<std::string, int> stateSizes;
	for (const auto& [stateName, state]: clayManager.getStates())
		stateSizes.emplace(stateName, static_cast<int>(state->getProvinces().size()));
	sourceWorld.getCountryManager().mergeStateFragments(locationStates, stateSizes, sourceWorld.getProvinceManager());
}

void V3::World::createSubStatesAndCountries(const EU5::World& sourceWorld, const commonItems::ModFilesystem& vanillaFS, const commonItems::ModFilesystem& dwFS)
{
	// chunks and substate generation
	clayManager.generateChunks(provinceMapper, sourceWorld.getProvinceManager());
	clayManager.unDisputeChunkOwnership(sourceWorld.getCountryManager().getCountries());
	clayManager.splitChunksIntoSubStates();

	Log(LogLevel::Progress) << "47 %";
	// initializing countries from eu5 and vanilla
	politicalManager.initializeVanillaCountries(dwFS, vanillaFS);
	politicalManager.loadCountryMapper(countryMapper);
	politicalManager.importEU5Countries(sourceWorld.getCountryManager().getCountries());

	Log(LogLevel::Progress) << "48 %";
	// assigning clay to countries
	clayManager.assignSubStateOwnership(politicalManager.getCountries(), *countryMapper);

	Log(LogLevel::Progress) << "49 %";
	// soaking up vanilla pops
	popManager.initializeVanillaPops(vanillaFS, configBlock.populationMultiplier);
	popManager.initializeDWPops(dwFS, configBlock.populationMultiplier);
	popManager.injectReligionsIntoVanillaPops(cultureMapper.getV3CultureDefinitions());
	popManager.injectReligionsIntoDWPops(cultureMapper.getV3CultureDefinitions());

	// inject vanilla substates into map holes, Decentralized World where vanilla won't do.
	clayManager.injectVanillaSubStates(vanillaFS, dwFS, politicalManager, popManager);

	Log(LogLevel::Progress) << "50 %";
	// Whatever's left gets shoved into substates now, before demographics, as in Save population those substates may carry EU5 people
	// of unowned land - and decentralized countries generated for them want to know who these people are.
	clayManager.shoveRemainingProvincesIntoSubStates();
	if (configBlock.population == Configuration::POPULATION::Save)
		clayManager.transferUnownedPeople();

	// handling demographics
	popManager.convertDemographics(clayManager, cultureMapper, religionMapper, sourceWorld.getCultureLoader(), sourceWorld.getReligionLoader());

	Log(LogLevel::Progress) << "51 %";
	// generating decentralized countries
	politicalManager.generateDecentralizedCountries(clayManager, popManager);

	Log(LogLevel::Progress) << "52 %";
	// converting all 3 types of countries - generated decentralized, extinct vanilla-only, and EU5 imports.
	politicalManager.convertAllCountries(clayManager,
		 cultureMapper,
		 religionMapper,
		 sourceWorld.getCultureLoader(),
		 sourceWorld.getReligionLoader(),
		 localizationLoader,
		 sourceWorld.getLocalizationLoader(),
		 configBlock.downTiers);
}

void V3::World::convertPolitics(const EU5::World& sourceWorld)
{
	Log(LogLevel::Progress) << "53 %";
	politicalManager.attemptColonialTagReplacement(cultureMapper.getColonialRegionMapper(), clayManager);

	Log(LogLevel::Progress) << "54 %";
	popManager.generatePops(clayManager, configBlock.population, configBlock.populationMultiplier);
	popManager.applyHomeLands(clayManager);
	politicalManager.seatLandlessCountries(clayManager);

	Log(LogLevel::Progress) << "55 %";
	cultureMapper.generateCultureDefinitions("configurables/name_lists.txt",
		 "configurables/name_list_map.txt",
		 "configurables/culture_trait_heritage_map.txt",
		 "configurables/culture_trait_language_map.txt",
		 "configurables/culture_trait_tradition_map.txt",
		 clayManager,
		 sourceWorld.getCultureLoader(),
		 sourceWorld.getReligionLoader(),
		 sourceWorld.getLocalizationLoader());

	Log(LogLevel::Progress) << "56 %";
	politicalManager.determineAndApplyWesternization(cultureMapper, configBlock.euroCentric);
	politicalManager.generateSecessionNations(clayManager, cultureMapper, localizationLoader, sourceWorld.getCountryManager().getDeadCountries());
	Log(LogLevel::Progress) << "57 %";
	politicalManager.setupTech();
	Log(LogLevel::Progress) << "58 %";
	politicalManager.setupLaws(cultureMapper, clayManager);
	politicalManager.convertDiplomacy(sourceWorld.getDiplomacyManager().getAgreements(), datingData.lastEU5Date);
	if (configBlock.formBlocs == Configuration::FORMBLOCS::Enabled)
	{
		politicalManager.createPowerBlocs();
	}
	if (configBlock.formBlocs != Configuration::FORMBLOCS::Disabled)
	{
		politicalManager.createHREPowerBloc(!sourceWorld.getHREmperor().empty(), sourceWorld.isHREDecentralized(), sourceWorld.getHRELocalizations());
	}
	politicalManager.convertRivals();
	politicalManager.convertTruces(datingData.lastEU5Date);
}

void V3::World::convertCharactersAndFlags(const EU5::World& sourceWorld, const commonItems::ModFilesystem& allFS)
{
	Log(LogLevel::Progress) << "59 %";
	clayManager.squashAllSubStates(politicalManager);
	Log(LogLevel::Progress) << "60 %";
	clayManager.redistributeResourcesAndLandshares(static_cast<int>(definesLoader.getSplitStatePrimeLandWeight()));

	Log(LogLevel::Progress) << "61 %";
	cultureMapper.injectReligionsIntoCultureDefs(clayManager);
	Log(LogLevel::Progress) << "62 %";
	politicalManager.convertCharacters(datingData.lastEU5Date,
		 configBlock.startDate,
		 clayManager,
		 cultureMapper,
		 religionMapper,
		 sourceWorld.getCultureLoader(),
		 sourceWorld.getReligionLoader(),
		 sourceWorld.getLocalizationLoader());

	Log(LogLevel::Progress) << "63 %";
	flagCrafter.loadAvailableFlags(allFS); // Decentralized World's coats go into the mod with ours.
	flagCrafter.loadEU5Textures(sourceWorld.getEU5ModFS());
	Log(LogLevel::Progress) << "64 %";
	flagCrafter.distributeAvailableFlags(politicalManager.getCountries(),
		 sourceWorld.getCoatOfArmsLoader(),
		 sourceWorld.getFlagDefinitionLoader(),
		 sourceWorld.getNamedColorLoader().getColorFactory(),
		 sourceWorld.getCurrentAge(),
		 datingData.lastEU5Date);
}

void V3::World::fitCountriesToTheWorld(const EU5::World& sourceWorld)
{
	Log(LogLevel::Progress) << "65 %";
	// Major formables are fitted to the world: their cultures take in our converted kin, and their land follows where those cultures live.
	politicalManager.alterMajorFormables(clayManager, cultureMapper);
	Log(LogLevel::Progress) << "66 %";
	politicalManager.expandReleasablesFootprint(clayManager);
	politicalManager.alterReleasablesReligion();
	militaryManager.convertForces(sourceWorld, politicalManager.getCountries(), clayManager, provinceMapper, unitTypeMapper, politicalManager.getLawsMap());
	Log(LogLevel::Progress) << "67 %";
	Log(LogLevel::Progress) << "68 %";
	clayManager.filterInvalidClaims(politicalManager);
	Log(LogLevel::Progress) << "69 %";
	politicalManager.alterIGIdeologies(cultureMapper, religionMapper, clayManager);
	politicalManager.generateAIStrategies(clayManager);
	politicalManager.generateAISecretGoals(clayManager);
	Log(LogLevel::Progress) << "70 %";
	popManager.liberateSlaves(politicalManager);
	// EU5 slaves come with cultures of their own, so nobody's culture is altered here.
	politicalManager.incorporateStates(cultureMapper, clayManager);
	politicalManager.designateTreatyPorts(clayManager, datingData.lastEU5Date);
	politicalManager.distributeColonialClaims(clayManager);
	politicalManager.convertWars(sourceWorld.getWarManager().getWars()); // after the claims, as a claimed capital changes the play.
	clayManager.shareHarbors(politicalManager.getCountries());
	clayManager.designatePortSites(politicalManager.getCountries());
}

void V3::World::buildEconomy()
{
	// Place starting buildings for all centralized countries
	Log(LogLevel::Progress) << "71 %";
	// Vanilla population already lives where vanilla land can feed it.
	economyManager.settleLandless(politicalManager.getCountries(),
		 politicalManager.getLawsMap(),
		 definesLoader,
		 configBlock.population == Configuration::POPULATION::Save);
	economyManager.loadCentralizedStates(politicalManager.getCountries());
	Log(LogLevel::Progress) << "72 %";
	economyManager.assignCountryCPBudgets(politicalManager, configBlock.economy);
	Log(LogLevel::Progress) << "73 %";
	economyManager.balanceNationalBudgets();
	Log(LogLevel::Progress) << "74 %";
	economyManager.assignSubStateCPBudgets(configBlock.economy);
	Log(LogLevel::Progress) << "75 %";
	economyManager.buildBuildings(politicalManager.getLawsMap(),
		 cultureMapper.getV3CultureDefinitions(),
		 religionMapper.getV3ReligionDefinitions(),
		 definesLoader);
	Log(LogLevel::Progress) << "76 %";
	economyManager.setPMs();
	economyManager.balanceTreasuries(); // after PMs, they decide what a level costs; before investment, which needs final levels.
	economyManager.investCapital(politicalManager.getCountries());
	economyManager.inheritTreasuriesAndPrestige(politicalManager.getCountries());
	economyManager.dropUnbuiltBuildings();
}

void V3::World::localize()
{
	localizationManager.localizeCountries(politicalManager.getCountries(), vanillaLocalizationLoader);
	localizationManager.localizeReligions(religionMapper.getV3ReligionDefinitions(), vanillaLocalizationLoader);
	localizationManager.localizeCultures(cultureMapper.getV3CultureDefinitions(), vanillaLocalizationLoader);
	localizationManager.localizeCharacters(politicalManager.getCountries(), vanillaLocalizationLoader);
}

void V3::World::primeLaFabricaDeColor(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading colors.";
	namedColors.loadColors(modFS);
	Log(LogLevel::Info) << "<> Loaded " << laFabricaDeColor.getRegisteredColors().size() << " colors.";
}
