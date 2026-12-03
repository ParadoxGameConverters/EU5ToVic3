#include "V3World.h"
#include "CommonFunctions.h"
#include "Configuration.h"
#include "EU5World/World.h"
#include "Log.h"
#include "ModLoader/ModLoader.h"
#include "OSCompatibilityLayer.h"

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

	Log(LogLevel::Progress) << "45 %";
	Log(LogLevel::Info) << "* Soaking up the shine *";
	primeLaFabricaDeColor(configuration);
	clayManager.loadAdjacencies("configurables/province_adjacencies.txt");
	clayManager.initializeVanillaStates(dwFS);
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
	// TODO: EU5 - westernization.txt speaks pre-1.8 Vic3 culture traits. Westernization itself waits on EU5 advances.
	Log(LogLevel::Info) << "><  Westernization rules are not ported yet.";
	// TODO: EU5 - population setup, idea effects, tech setup, laws, diplomacy, character traits, colonial tags, major formables,
	// IG ideologies, AI strategies and secret goals. Their configurables still speak EU4.
	Log(LogLevel::Info) << "><  Political mappers beyond country tiers are not ported yet.";
	politicalManager.loadCountryTierMapperRules("configurables/country_tiers.txt");
	popManager.loadMinorityPopRules("configurables/minority_pops.txt");
	// TODO: EU5 - slave_culture_map.txt, once EU5 slaves are understood.
	cultureMapper.expandCulturalMappings(clayManager, sourceWorld.getCultureLoader(), sourceWorld.getReligionLoader());
	localizationLoader.scrapeLocalizations(dwFS);
	vanillaLocalizationLoader.scrapeLocalizations(blankModFS);
	cultureMapper.loadCultureDefinitions(allFS);
	cultureMapper.loadTraitDefinitions(allFS);
	// TODO: EU5 - economyManager.loadMappersAndConfigs(allFS), once there's an economy to speak of.
	definesLoader.loadDefines(allFS);


	Log(LogLevel::Info) << "*** Hello Vicky 3, creating world. ***";
	Log(LogLevel::Progress) << "46 %";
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
	politicalManager
		 .convertAllCountries(clayManager, cultureMapper, religionMapper, sourceWorld.getCultureLoader(), sourceWorld.getReligionLoader(), localizationLoader);

	Log(LogLevel::Progress) << "53 %";
	// TODO: EU5 - attemptColonialTagReplacement, once colonial_tags.txt speaks EU5.
	Log(LogLevel::Info) << "><  Colonial tag replacement is not ported yet.";

	Log(LogLevel::Progress) << "54 %";
	popManager.generatePops(clayManager, configBlock.population, configBlock.populationMultiplier);
	popManager.applyHomeLands(clayManager);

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
	// TODO: EU5 - determineAndApplyWesternization
	Log(LogLevel::Info) << "><  Westernization is not ported yet.";
	Log(LogLevel::Progress) << "57 %";
	// TODO: EU5 - setupTech
	Log(LogLevel::Info) << "><  Technology is not ported yet.";
	Log(LogLevel::Progress) << "58 %";
	// TODO: EU5 - setupLaws, convertDiplomacy, power blocs, rivals, truces
	Log(LogLevel::Info) << "><  Laws, diplomacy, power blocs, rivals and truces are not ported yet.";

	Log(LogLevel::Progress) << "59 %";
	clayManager.squashAllSubStates(politicalManager);
	Log(LogLevel::Progress) << "60 %";
	clayManager.redistributeResourcesAndLandshares(static_cast<int>(definesLoader.getSplitStatePrimeLandWeight()));

	Log(LogLevel::Progress) << "61 %";
	cultureMapper.injectReligionsIntoCultureDefs(clayManager);
	Log(LogLevel::Progress) << "62 %";
	// TODO: EU5 - convertCharacters
	Log(LogLevel::Info) << "><  Characters are not ported yet.";

	Log(LogLevel::Progress) << "63 %";
	// TODO: EU5 - flagCrafter.loadCustomColors, loadAvailableFlags
	Log(LogLevel::Info) << "><  Flag crafting is not ported yet. Vic3 will hand out its own flags.";
	Log(LogLevel::Progress) << "64 %";
	// TODO: EU5 - flagCrafter.distributeAvailableFlags

	Log(LogLevel::Progress) << "65 %";
	// TODO: EU5 - injectDynamicCulturesIntoFormables
	Log(LogLevel::Progress) << "66 %";
	// TODO: EU5 - expandReleasablesFootprint, alterReleasablesReligion
	Log(LogLevel::Progress) << "67 %";
	// TODO: EU5 - alterMajorFormables
	Log(LogLevel::Info) << "><  Formables and releasables are not ported yet.";
	Log(LogLevel::Progress) << "68 %";
	clayManager.filterInvalidClaims(politicalManager);
	Log(LogLevel::Progress) << "69 %";
	// TODO: EU5 - alterIGIdeologies, generateAIStrategies, generateAISecretGoals
	Log(LogLevel::Info) << "><  IG ideologies and AI are not ported yet.";
	Log(LogLevel::Progress) << "70 %";
	// TODO: EU5 - liberateSlaves, alterSlaveCultures, incorporateStates, designateTreatyPorts, distributeColonialClaims
	Log(LogLevel::Info) << "><  Slavery, incorporation, treaty ports and colonial claims are not ported yet.";

	// Place starting buildings for all centralized countries
	Log(LogLevel::Progress) << "71 %";
	// TODO: EU5 - the whole economy: centralized states, CP budgets, balancing, substate budgets, buildings, investment, PMs.
	Log(LogLevel::Info) << "><  Economy is not ported yet. Vic3 will start everyone with nothing built.";
	Log(LogLevel::Progress) << "72 %";
	Log(LogLevel::Progress) << "73 %";
	Log(LogLevel::Progress) << "74 %";
	Log(LogLevel::Progress) << "75 %";
	Log(LogLevel::Progress) << "76 %";

	Log(LogLevel::Info) << "*** Goodbye, Vicky 3, and godspeed. ***";
}

void V3::World::primeLaFabricaDeColor(const Configuration& configuration)
{
	Log(LogLevel::Info) << "-> Loading colors.";
	for (const auto& file: commonItems::GetAllFilesInFolder(configuration.getVic3Path() / "common/named_colors"))
	{
		if (file.extension() != ".txt")
			continue;
		namedColors.loadColors(configuration.getVic3Path() / "common/named_colors" / file);
	}
	Log(LogLevel::Info) << "<> Loaded " << laFabricaDeColor.getRegisteredColors().size() << " colors.";
}
