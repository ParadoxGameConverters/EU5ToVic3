#include "World.h"
#include "AdvanceCategoryMapper/AdvanceCategoryMapper.h"
#include "CoastalMapper/CoastalMapper.h"
#include "ColonialCleanupMapper/ColonialCleanupMapper.h"
#include "CommonRegexes.h"
#include "Configuration.h"
#include "ConverterVersion.h"
#include "GameVersion.h"
#include "Log.h"
#include "ModLoader/ModNames.h"
#include "NationMergeMapper/NationMergeMapper.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include "rakaly.h"
#include "zip.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <ios>
#include <istream>
#include <memory>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>

EU5::World::World(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion):
	 EU5Path(theConfiguration->getEU5Path())
{
	Log(LogLevel::Info) << "*** Hello EU5, loading World. ***";
	saveGame.path = theConfiguration->getEU5SaveGamePath();
	Log(LogLevel::Progress) << "6 %";

	Log(LogLevel::Info) << "-> Verifying EU5 save.";
	verifySave();
	Log(LogLevel::Progress) << "7 %";

	importSave(theConfiguration, converterVersion);
	buildModFilesystem();
	bootLoaders();

	Log(LogLevel::Info) << "*** Building world ***";

	Log(LogLevel::Info) << "-> Classifying Provinces According to Aesthetic Principles";
	provinceManager.classifyLocations(defaultMapParser);
	Log(LogLevel::Progress) << "17 %";

	Log(LogLevel::Info) << "-> Telling Natives From Newcomers";
	cultureManager.flagCulturesFromMissingMods(cultureLoader); // Before the injection, after which we know every save culture by name.
	cultureLoader.injectSaveCultures(cultureManager.getCultures());
	religionManager.flagReligionsFromMissingMods(religionLoader); // Before the injection, which takes the flagged ones in.
	religionLoader.injectSaveReligions(religionManager.getReligions());
	Log(LogLevel::Progress) << "18 %";

	Log(LogLevel::Info) << "-> Untangling the Ball of Yarn";
	crosslinkDatabases();

	if (theConfiguration->configBlock.worldConsolidation)
		mergeNations();
	if (theConfiguration->configBlock.colonialCleanup != Configuration::COLONIALCLEANUP::None)
		cleanUpColonies(*theConfiguration);
	Log(LogLevel::Progress) << "25 %";

	Log(LogLevel::Info) << "-> Teaching Countries Their Names";
	countryManager.injectLocalizations(localizationLoader);
	countryManager.flagCustomColors(countrySetupLoader);
	countryManager.flagCustomNames(countrySetupLoader);
	Log(LogLevel::Progress) << "27 %";

	Log(LogLevel::Info) << "-> Dropping Dead, Empty and/or Coreless Nations";
	countryManager.filterDeadNations(theConfiguration->configBlock.removeType, provinceManager);
	Log(LogLevel::Info) << "-> Loading Countries into Wars."; // once merges and colonial cleanup have said who ate whom.
	warManager.linkCountries(countryManager);
	Log(LogLevel::Progress) << "29 %";

	Log(LogLevel::Info) << "-> Counting Heads";
	countHeads();
	Log(LogLevel::Progress) << "39 %";

	Log(LogLevel::Info) << "*** Good-bye EU5, you served us well. ***";
	Log(LogLevel::Progress) << "40 %";
}

void EU5::World::importSave(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion)
{
	Log(LogLevel::Progress) << "\t* Importing Save. *";
	auto metaData = std::istringstream(saveGame.metadata);
	auto gameState = std::istringstream(saveGame.gamestate);
	registerKeys(theConfiguration, converterVersion);
	parseStream(metaData);
	if (!saveGame.metadata.empty())
		saveGame.parsedMeta = true;
	parseStream(gameState);
	clearRegisteredKeywords();
	Log(LogLevel::Progress) << "\t* Import Complete. *";
	Log(LogLevel::Progress) << "15 %";
}

void EU5::World::buildModFilesystem()
{
	// With mods loaded we can init stuff that requires them. Installed DLCs go in first, under the mods, as the game itself treats them as
	// part of the base game.
	Log(LogLevel::Info) << "-> Unpacking DLCs.";
	dlcLoader.loadDLCs(EU5Path);
	auto layers = dlcLoader.getDLCs();
	layers.insert(layers.end(), mods.begin(), mods.end());
	modFS = commonItems::ModFilesystem(EU5Path, layers);
}

void EU5::World::bootLoaders()
{
	Log(LogLevel::Info) << "-> Booting Loaders:";
	Log(LogLevel::Info) << "\t\tRegions";
	regionManager.loadRegions(modFS);
	Log(LogLevel::Info) << "\t\tLand and Water";
	defaultMapParser.loadDefaultMap(modFS);
	Log(LogLevel::Info) << "\t\tPaint Buckets";
	namedColorLoader.loadNamedColors(modFS); // Everything else is colored by name, so colors go first.
	Log(LogLevel::Info) << "\t\tReligions";
	religionLoader.loadReligions(modFS, namedColorLoader.getColorFactory());
	Log(LogLevel::Info) << "\t\tCultures and Tongues";
	cultureLoader.loadCultures(modFS, namedColorLoader.getColorFactory());
	cultureLoader.loadNativeCultures(modFS);
	Log(LogLevel::Info) << "\t\tCountry Setups";
	countrySetupLoader.loadCountrySetups(modFS, namedColorLoader.getColorFactory());
	countrySetupLoader.loadFormables(modFS, namedColorLoader.getColorFactory());
	Log(LogLevel::Info) << "\t\tLocalizations";
	localizationLoader.loadLocalizations(modFS);
	Log(LogLevel::Info) << "\t\tAdvances";
	mappers::AdvanceCategoryMapper advanceCategoryMapper;
	advanceCategoryMapper.loadMappingRules("configurables/advance_categories.txt");
	advanceLoader.loadAdvances(modFS, advanceCategoryMapper);
	Log(LogLevel::Info) << "\t\tHeraldry";
	coatOfArmsLoader.loadCoatsOfArms(modFS);
	flagDefinitionLoader.loadFlagDefinitions(modFS);
	if (!saveGame.coatsOfArms.empty())
	{
		auto dynamicStream = std::stringstream(saveGame.coatsOfArms);
		coatOfArmsLoader.loadDynamicCoatsOfArms(dynamicStream); // After the installation's, so the save's own coats win.
	}
	Log(LogLevel::Info) << "\t\tRegiments and Ships";
	unitTypeLoader.loadUnitTypes(modFS);
	Log(LogLevel::Progress) << "16 %";
}

void EU5::World::mergeNations()
{
	Log(LogLevel::Info) << "-> Merging Nations";
	mappers::NationMergeMapper nationMergeMapper;
	nationMergeMapper.loadNationMerge("configurables/merge_nations.txt");
	countryManager.mergeNations(nationMergeMapper, provinceManager, regionManager, organizationManager, diplomacyManager);
}

void EU5::World::cleanUpColonies(const Configuration& theConfiguration)
{
	Log(LogLevel::Info) << "-> Handing Colonial Holdings to the Colonies";
	mappers::ColonialCleanupMapper colonialCleanupMapper;
	colonialCleanupMapper.loadColonialCleanup("configurables/colonial_cleanup.txt");
	mappers::CoastalMapper locationAdjacencies;
	locationAdjacencies.loadAdjacencies("configurables/location_adjacencies.txt");
	locationAdjacencies.addAdjacencies(defaultMapParser.getCrossings()); // The file knows only what touches on the map, not the straits.
	countryManager.cleanUpColonies(colonialCleanupMapper,
		 regionManager,
		 provinceManager,
		 locationAdjacencies,
		 theConfiguration.configBlock.colonialCleanup == Configuration::COLONIALCLEANUP::Extreme,
		 theConfiguration.configBlock.absorbColonies);
}

void EU5::World::registerKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion)
{
	registerMetaKeys(theConfiguration, converterVersion);
	registerGamestateKeys();
}

void EU5::World::registerMetaKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion)
{
	metaPreParser.registerRegex("SAV.*", [](const std::string& unused, std::istream& theStream) {
	});
	metaPreParser.registerKeyword("meta_data", [this](std::istream& theStream) {
		metaParser.parseStream(theStream);
		saveGame.parsedMeta = true;
	});
	metaPreParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	metaParser.registerKeyword("date", [this](std::istream& theStream) {
		datingData.lastEU5Date = date(commonItems::getString(theStream));
		Log(LogLevel::Info) << "\t-> Last date set to: " << datingData.lastEU5Date;
	});
	metaParser.registerKeyword("playthrough_name", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Playthrough Name: " << commonItems::getString(theStream);
	});
	metaParser.registerKeyword("save_label", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Save Label: " << commonItems::getString(theStream);
	});
	metaParser.registerKeyword("version", [this, converterVersion, theConfiguration](std::istream& theStream) {
		const commonItems::singleString versionString(theStream);
		version = GameVersion(versionString.getString());
		Log(LogLevel::Info) << "\t-> Savegame version: " << version.toString();
		verifySaveVersion(*theConfiguration, converterVersion);
	});
	metaParser.registerKeyword("player_country_name", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Player Country Name: " << commonItems::getString(theStream);
	});
	metaParser.registerKeyword("compatibility", [this](std::istream& theStream) {
		compatibilityParser.parseStream(theStream);
	});
	metaParser.registerKeyword("playthrough_playset_info", [this, theConfiguration](std::istream& theStream) {
		locateUsedMods(theStream, *theConfiguration);
	});
	metaParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	compatibilityParser.registerKeyword("locations", [this](std::istream& theStream) {
		registerLocations(theStream);
	});
	compatibilityParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::World::registerGamestateKeys()
{
	registerRegex("SAV.*", [](const std::string& unused, std::istream& theStream) {
	});
	registerKeyword("metadata", [this](std::istream& theStream) {
		if (saveGame.parsedMeta)
		{
			commonItems::ignoreItem("unused", theStream);
		}
		else
		{
			metaParser.parseStream(theStream);
			saveGame.parsedMeta = true;
		}
	});
	registerKeyword("locations", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Locations";
		provinceManager.loadProvinces(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << provinceManager.getAllLocations().size() << " provinces.";
	});
	registerKeyword("current_age", [this](std::istream& theStream) {
		currentAge = commonItems::getString(theStream);
		Log(LogLevel::Info) << "\t-> Current age: " << currentAge;
	});
	registerRegex("coat_of_arms|coat_of_arms_manager", [this](const std::string& unused, std::istream& theStream) {
		saveGame.coatsOfArms = commonItems::stringOfItem(theStream).getString();
	});
	registerKeyword("countries", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Countries";
		countryManager.loadCountries(theStream);
		Log(LogLevel::Info) << "	<> Imported " << countryManager.getCountries().size() << " countries.";
	});
	registerKeyword("population", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Pops";
		popManager.loadPops(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << popManager.getPops().size() << " pops.";
	});
	registerKeyword("building_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Buildings";
		buildingManager.loadBuildings(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << buildingManager.getBuildings().size() << " buildings.";
	});
	registerKeyword("culture_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Cultures";
		cultureManager.loadCultures(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << cultureManager.getCultures().size() << " cultures.";
	});
	registerKeyword("religion_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Religions";
		religionManager.loadReligions(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << religionManager.getReligions().size() << " religions.";
	});
	registerKeyword("character_db", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Characters";
		characterManager.loadCharacters(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << characterManager.getCharacters().size() << " characters.";
	});
	registerKeyword("dynasty_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Dynasties";
		dynastyManager.loadDynasties(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << dynastyManager.getDynasties().size() << " dynasties.";
	});
	registerKeyword("diplomacy_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Diplomacy";
		diplomacyManager.loadDiplomacy(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << diplomacyManager.getAgreements().size() << " agreements.";
	});
	registerKeyword("international_organization_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing International Organizations";
		organizationManager.loadOrganizations(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << organizationManager.getOrganizations().size() << " international organizations.";
	});
	registerKeyword("subunit_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Regiments and Ships";
		subunitManager.loadSubunits(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << subunitManager.getSubunits().size() << " regiments and ships.";
	});
	registerKeyword("loan_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Loans";
		countryManager.loadLoans(theStream);
	});
	registerKeyword("war_manager", [this](std::istream& theStream) {
		Log(LogLevel::Info) << "\t-> Importing Wars";
		warManager.loadWars(theStream);
		Log(LogLevel::Info) << "\t<> Imported " << warManager.getWars().size() << " wars.";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::World::verifySaveVersion(const Configuration& theConfiguration, const commonItems::ConverterVersion& converterVersion) const
{
	if (converterVersion.getMinSource() > version)
	{
		Log(LogLevel::Error) << "Converter requires a minimum save from v" << converterVersion.getMinSource().toShortString();
		throw std::runtime_error("Savegame vs converter version mismatch!");
	}
	if (!converterVersion.getMaxSource().isLargerishThan(version))
	{
		Log(LogLevel::Error) << "Converter requires a maximum save from v" << converterVersion.getMaxSource().toShortString();
		throw std::runtime_error("Savegame vs converter version mismatch!");
	}
	if (theConfiguration.getEU5Version() && version > *theConfiguration.getEU5Version())
	{
		Log(LogLevel::Error) << "Installation version: " << theConfiguration.getEU5Version()->toString()
									<< " is older than savegame version: " << version.toString() << "! This is a no-go!";
		throw std::runtime_error("Savegame vs installation version mismatch!");
	}
}

void EU5::World::locateUsedMods(std::istream& theStream, const Configuration& theConfiguration)
{
	Log(LogLevel::Info) << "-> Detecting used mods.";
	const ModNames modNames(theStream);
	Log(LogLevel::Info) << "<> Savegame claims " << modNames.getUsedMods().size() << " mods used:";
	Mods incomingMods;
	for (const auto& [modName, modVersion]: modNames.getUsedMods())
	{
		// Mods missing when saving are recorded by their folder instead of their name.
		if (modName.find_first_of("/\\") != std::string::npos)
			incomingMods.emplace_back("", std::filesystem::u8path(modName));
		else
			incomingMods.emplace_back(modName, "");
		Log(LogLevel::Info) << "---> " << modName << " (" << modVersion << ")";
	}
	// Only for debugging: a mod dropped mid-game may have brought definitions the save still points to, and they're gone now.
	if (!modNames.getDroppedMods().empty())
	{
		Log(LogLevel::Debug) << "<> Savegame dropped " << modNames.getDroppedMods().size() << " mods along the way:";
		for (const auto& [modName, modVersions]: modNames.getDroppedMods())
		{
			std::string versions;
			for (const auto& modVersion: modVersions)
				versions += (versions.empty() ? "" : ", ") + modVersion;
			Log(LogLevel::Debug) << "---> " << modName << " [" << versions << "]";
		}
	}
	if (incomingMods.empty())
		return;

	const auto modFolders = findModFolders(theConfiguration);
	if (modFolders.empty())
	{
		Log(LogLevel::Warning) << "No EU5 mod folders found, neither in the documents nor in the Steam Workshop. Converting without mods, at your risk.";
		return;
	}

	// Let's locate, verify and potentially update those mods immediately.
	commonItems::ModLoader modLoader;
	modLoader.loadMods(modFolders, incomingMods);
	mods = modLoader.getMods();

	Log(LogLevel::Info) << "<> Using " << mods.size() << " of " << incomingMods.size() << " mods:";
	for (const auto& mod: mods)
		Log(LogLevel::Info) << "---> " << mod.name << ": " << mod.path.string();
}

std::vector<std::filesystem::path> EU5::World::findModFolders(const Configuration& theConfiguration)
{
	// Local mods live in documents/mod, Steam Workshop ones in steamapps/workshop/content/3450310. Either can be missing on a given machine.
	std::vector<std::filesystem::path> modFolders;
	for (const auto& modFolder: {theConfiguration.getEU5DocumentsPath() / "mod", theConfiguration.getEU5SteamModPath()})
		if (!modFolder.empty() && commonItems::DoesFolderExist(modFolder))
			modFolders.emplace_back(modFolder);
	return modFolders;
}

void EU5::World::registerLocations(std::istream& theStream)
{
	// Everything in the save that points at a location does so by its place in this list, counted from 1.
	Log(LogLevel::Info) << "\t-> Registering Provinces";
	const auto& locationsSrc = commonItems::stringList(theStream).getStrings();
	if (locationsSrc.empty())
		throw std::runtime_error("No locations in metadata. This is unacceptable.");

	int locationID = 0;
	for (const auto& location: locationsSrc)
	{
		locationID++;
		provinceManager.registerLocation(locationID, location);
	}
	const auto& firstLocation = provinceManager.getSeenLocationByID(1);
	const auto& lastLocation = provinceManager.getSeenLocationByID(locationID);
	if (firstLocation && lastLocation)
		Log(LogLevel::Info) << "\t<> Registered " << locationID << " locations, from " << firstLocation->getName() << "(1) to " << lastLocation->getName() << "("
								  << locationID << ").";
	else
		Log(LogLevel::Info) << "\t<> Registered " << provinceManager.getSeenLocations().size() << " locations.";
}

void EU5::World::crosslinkDatabases()
{
	// The save speaks in IDs. Here we turn them into tags, names and pointers. Anything pointing into the void gets a warning and a
	// sensible default, never an exception. Saves that went through a mod or three are expected to be a bit broken.

	Log(LogLevel::Info) << "-> Loading Cultures into Countries.";
	countryManager.linkCultures(cultureManager);
	Log(LogLevel::Info) << "-> Loading Religions into Countries.";
	countryManager.linkReligions(religionManager);
	Log(LogLevel::Info) << "-> Loading Countries into Locations.";
	provinceManager.linkCountries(countryManager);
	Log(LogLevel::Info) << "-> Loading Locations into Countries.";
	countryManager.linkLocations(provinceManager);
	Log(LogLevel::Info) << "-> Loading Cultures into Locations.";
	provinceManager.linkCultures(cultureManager);
	Log(LogLevel::Info) << "-> Loading Religions into Locations.";
	provinceManager.linkReligions(religionManager);
	Log(LogLevel::Info) << "-> Loading Cultures into Pops.";
	popManager.linkCultures(cultureManager);
	Log(LogLevel::Info) << "-> Loading Religions into Pops.";
	popManager.linkReligions(religionManager);
	Log(LogLevel::Info) << "-> Loading Pops into Locations.";
	provinceManager.linkPops(popManager, countryManager);
	Log(LogLevel::Info) << "-> Loading Buildings into Locations.";
	provinceManager.linkBuildings(buildingManager);
	Log(LogLevel::Info) << "-> Loading Cultures into Characters.";
	characterManager.linkCultures(cultureManager);
	Log(LogLevel::Info) << "-> Loading Religions into Characters.";
	characterManager.linkReligions(religionManager);
	Log(LogLevel::Info) << "-> Loading Dynasties into Characters.";
	characterManager.linkDynasties(dynastyManager);
	Log(LogLevel::Info) << "-> Loading Characters into Countries.";
	countryManager.linkCharacters(characterManager);
	Log(LogLevel::Info) << "-> Loading Countries into International Organizations.";
	organizationManager.linkCountries(countryManager); // after the rulers, who tell us who's senior in a union.
	Log(LogLevel::Info) << "-> Loading Countries into Agreements.";
	diplomacyManager.linkCountries(countryManager);
	Log(LogLevel::Info) << "-> Loading Personal Unions into Agreements.";
	diplomacyManager.importUnions(organizationManager);
	Log(LogLevel::Info) << "-> Loading Agreements into Countries.";
	countryManager.linkDiplomacy(diplomacyManager);
	Log(LogLevel::Info) << "-> Loading International Organizations into Countries.";
	countryManager.linkInternationalOrganizations(organizationManager);
	Log(LogLevel::Info) << "-> Loading Advances into Countries.";
	countryManager.linkAdvances(advanceLoader);
	Log(LogLevel::Info) << "-> Loading Loans into Countries.";
	countryManager.linkLoans();
}

std::string EU5::World::getHREmperor() const
{
	for (const auto& [tag, country]: countryManager.getCountries())
		if (country->isHREmperor())
			return tag;
	return {};
}

bool EU5::World::isHREDecentralized() const
{
	const auto& hre = organizationManager.getOrganization("hre");
	return !hre || !hre->hasPolicy("erbkaisertum_policy");
}

std::map<std::string, std::string> EU5::World::getHRELocalizations() const
{
	if (const auto& locs = localizationLoader.getTextInEachLanguage("hre"); locs)
		return *locs;
	return {};
}

void EU5::World::countHeads() const
{
	auto ownedLocations = 0;
	auto pops = 0;
	auto population = 0.0;
	auto ownedPopulation = 0.0;
	for (const auto& location: provinceManager.getAllLocations() | std::views::values)
	{
		if (!location->getOwnerTag().empty())
		{
			++ownedLocations;
			ownedPopulation += location->getPopulation();
		}
		pops += static_cast<int>(location->getPops().size());
		population += location->getPopulation();
	}

	const auto landedCountries = std::ranges::count_if(countryManager.getCountries() | std::views::values, [](const auto& country) {
		return !country->getLocations().empty();
	});
	Log(LogLevel::Info) << ">> " << landedCountries << " of " << countryManager.getCountries().size() << " countries hold " << ownedLocations << " of "
							  << provinceManager.getAllLocations().size() << " locations.";
	Log(LogLevel::Info) << ">> " << pops << " pops make up " << static_cast<long long>(std::round(population * 1000)) << " people, "
							  << static_cast<long long>(std::round(ownedPopulation * 1000)) << " of them in owned locations.";
}

void EU5::World::verifySave()
{
	const std::ifstream saveFile(saveGame.path, std::ios::in | std::ios::binary);
	std::stringstream inStream;
	inStream << saveFile.rdbuf();
	saveGame.gamestate = inStream.str();

	const auto save = rakaly::parseEu5(saveGame.gamestate);
	if (const auto& melt = save.meltMeta(); melt)
	{
		Log(LogLevel::Info) << "Meta extracted successfully.";
		melt->writeData(saveGame.metadata);
	}
	else if (save.is_binary())
	{
		Log(LogLevel::Error) << "Binary Save and NO META!";
	}

	if (save.is_binary())
	{
		Log(LogLevel::Info) << "Gamestate is binary, melting.";
		const auto& melt = save.melt();
		if (melt.has_unknown_tokens())
		{
			Log(LogLevel::Error) << "Rakaly reports errors while melting ironman save!";
		}

		melt.writeData(saveGame.gamestate);
	}
	else
	{
		Log(LogLevel::Info) << "Gamestate is textual.";
		const auto& melt = save.melt();
		melt.writeData(saveGame.gamestate);
	}

	const auto& u8SavePath = saveGame.path.u8string(); // zip takes UTF-8 paths.
	zip_t* zip = zip_open(std::string(u8SavePath.begin(), u8SavePath.end()).c_str(), 0, 'r');
	const auto entriesCount = zip_entries_total(zip);
	if (entriesCount > 3)
		throw std::runtime_error("Unrecognized savegame structure!");

	// Always dump to disk for easier debug.
	std::ofstream metaDump("metaDump.txt");
	metaDump << saveGame.metadata;
	metaDump.close();

	std::ofstream saveDump("saveDump.txt");
	saveDump << saveGame.gamestate;
	saveDump.close();
}
