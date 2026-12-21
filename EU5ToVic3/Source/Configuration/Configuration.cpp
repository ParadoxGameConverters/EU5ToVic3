#include "Configuration.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "ConverterVersion.h"
#include "GameVersion.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <istream>
#include <stdexcept>
#include <string>

auto laFabricaDeColor = commonItems::Color::Factory();

Configuration::Configuration(const commonItems::ConverterVersion& converterVersion)
{
	Log(LogLevel::Info) << "Reading configuration file";
	registerKeys();
	parseFile("configuration.txt");
	clearRegisteredKeywords();
	setOutputName();
	verifyEU5Path();
	verifyEU5Version(converterVersion);
	verifyVic3Path();
	verifyVic3Version(converterVersion);
	Log(LogLevel::Progress) << "3 %";
}

Configuration::Configuration(std::istream& theStream, const commonItems::ConverterVersion& converterVersion)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	setOutputName();
	verifyEU5Path();
	verifyEU5Version(converterVersion);
	verifyVic3Path();
	verifyVic3Version(converterVersion);
}

void Configuration::registerKeys()
{
	registerPathKeys();
	registerOptionKeys();
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void Configuration::registerPathKeys()
{
	// ------ config stuff

	registerKeyword("SaveGame", [this](std::istream& theStream) {
		const auto path = commonItems::getString(theStream);
		EU5SaveGamePath = std::filesystem::u8path(path);
		Log(LogLevel::Info) << "EU5 savegame path: " << path;
	});
	registerKeyword("EU5Directory", [this](std::istream& theStream) {
		const auto path = commonItems::getString(theStream);
		EU5Path = std::filesystem::u8path(path);
		Log(LogLevel::Info) << "EU5 path: " << path;
	});
	registerKeyword("EU5DocumentsDirectory", [this](std::istream& theStream) {
		const auto path = commonItems::getString(theStream);
		EU5DocumentsPath = std::filesystem::u8path(path);
		Log(LogLevel::Info) << "EU5 documents path: " << path;
	});
	registerKeyword("EU5SteamModDirectory", [this](std::istream& theStream) {
		const auto path = commonItems::getString(theStream);
		EU5SteamModPath = std::filesystem::u8path(path);
		Log(LogLevel::Info) << "EU5 Steam mod path: " << path;
	});
	registerKeyword("Vic3Directory", [this](std::istream& theStream) {
		const auto path = commonItems::getString(theStream);
		Vic3Path = std::filesystem::u8path(path);
		Log(LogLevel::Info) << "Vic3 path: " << path;
	});
}

void Configuration::registerOptionKeys()
{
	// ------- options

	registerKeyword("start_date", [this](std::istream& theStream) {
		parseStartDate(theStream);
	});
	registerKeyword("remove_type", [this](std::istream& theStream) {
		parseRemoveType(theStream);
	});
	registerKeyword("population", [this](std::istream& theStream) {
		parsePopulation(theStream);
	});
	registerKeyword("euro_centrism", [this](std::istream& theStream) {
		parseEuroCentrism(theStream);
	});
	registerKeyword("formblocs", [this](std::istream& theStream) {
		parseFormBlocs(theStream);
	});
	registerKeyword("economy", [this](std::istream& theStream) {
		parseEconomy(theStream);
	});
	registerKeyword("downtiers", [this](std::istream& theStream) {
		const auto downTiersString = commonItems::getString(theStream);
		configBlock.downTiers = downTiersString != "no";
		Log(LogLevel::Info) << "Downgrade Tiers: " << (configBlock.downTiers ? "yes" : "no");
	});
	registerKeyword("colonial_cleanup", [this](std::istream& theStream) {
		const auto colonialCleanupString = commonItems::getString(theStream);
		if (colonialCleanupString == "no")
			configBlock.colonialCleanup = COLONIALCLEANUP::None;
		else if (colonialCleanupString == "extreme")
			configBlock.colonialCleanup = COLONIALCLEANUP::Extreme;
		else
			configBlock.colonialCleanup = COLONIALCLEANUP::Cleanup;
		Log(LogLevel::Info) << "Colonial Cleanup: " << colonialCleanupString;
	});
	registerKeyword("absorb_colonies", [this](std::istream& theStream) {
		configBlock.absorbColonies = commonItems::getString(theStream) == "yes";
		Log(LogLevel::Info) << "Absorb Colonies Next Door: " << (configBlock.absorbColonies ? "yes" : "no");
	});
	registerKeyword("world_consolidation", [this](std::istream& theStream) {
		configBlock.worldConsolidation = commonItems::getString(theStream) != "no";
		Log(LogLevel::Info) << "World Consolidation: " << (configBlock.worldConsolidation ? "yes" : "no");
	});
	registerKeyword("population_multiplier", [this](std::istream& theStream) {
		parsePopulationMultiplier(theStream);
	});
	registerKeyword("output_name", [this](std::istream& theStream) {
		const auto nameString = commonItems::getString(theStream);
		outputName = std::filesystem::u8path(nameString);
		Log(LogLevel::Info) << "Output Name: " << nameString;
	});
}

void Configuration::parseStartDate(std::istream& theStream)
{
	const auto startDateString = commonItems::getString(theStream);
	try
	{
		const auto startDate = std::stoi(startDateString);
		if (startDate == static_cast<int>(STARTDATE::Vanilla) || startDate == static_cast<int>(STARTDATE::Dynamic))
			configBlock.startDate = static_cast<STARTDATE>(startDate);
		else
			Log(LogLevel::Warning) << "Start date option " << startDateString << " is unknown, defaulting to vanilla start date.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Start date option " << startDateString << " is garbage, defaulting to vanilla start date.";
	}
	Log(LogLevel::Info) << "Start Date: " << static_cast<int>(configBlock.startDate);
}

void Configuration::parseRemoveType(std::istream& theStream)
{
	const auto removeTypeString = commonItems::getString(theStream);
	try
	{
		const auto removeType = std::stoi(removeTypeString);
		if (removeType >= static_cast<int>(DEADCORES::LeaveAll) && removeType <= static_cast<int>(DEADCORES::AllCores))
			configBlock.removeType = static_cast<DEADCORES>(removeType);
		else
			Log(LogLevel::Warning) << "Releasables removal option " << removeTypeString << " is unknown, removing dead ones.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Releasables removal option " << removeTypeString << " is garbage, removing dead ones.";
	}
	Log(LogLevel::Info) << "Releasables Removal: " << static_cast<int>(configBlock.removeType);
}

void Configuration::parsePopulation(std::istream& theStream)
{
	const auto populationString = commonItems::getString(theStream);
	try
	{
		const auto population = std::stoi(populationString);
		if (population == static_cast<int>(POPULATION::Save) || population == static_cast<int>(POPULATION::Vanilla))
			configBlock.population = static_cast<POPULATION>(population);
		else
			Log(LogLevel::Warning) << "Population option " << populationString << " is unknown, defaulting to EU5 save population.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Population option " << populationString << " is garbage, defaulting to EU5 save population.";
	}
	Log(LogLevel::Info) << "Population: " << static_cast<int>(configBlock.population);
}

void Configuration::parseEuroCentrism(std::istream& theStream)
{
	const auto euroCentrismString = commonItems::getString(theStream);
	try
	{
		const auto euroCentrism = std::stoi(euroCentrismString);
		if (euroCentrism == static_cast<int>(EUROCENTRISM::EuroCentric) || euroCentrism == static_cast<int>(EUROCENTRISM::VanillaImport))
			configBlock.euroCentric = static_cast<EUROCENTRISM>(euroCentrism);
		else
			Log(LogLevel::Warning) << "Eurocentrism option " << euroCentrismString << " is unknown, defaulting to EU5 advances.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Eurocentrism option " << euroCentrismString << " is garbage, defaulting to EU5 advances.";
	}
	Log(LogLevel::Info) << "Eurocentrism: " << static_cast<int>(configBlock.euroCentric);
}

void Configuration::parseFormBlocs(std::istream& theStream)
{
	const auto formBlocsString = commonItems::getString(theStream);
	try
	{
		const auto formBlocs = std::stoi(formBlocsString);
		if (formBlocs >= static_cast<int>(FORMBLOCS::Enabled) && formBlocs <= static_cast<int>(FORMBLOCS::HREOnly))
			configBlock.formBlocs = static_cast<FORMBLOCS>(formBlocs);
		else
			Log(LogLevel::Warning) << "Form blocs option " << formBlocsString << " is unknown, defaulting to forming them.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Form blocs option " << formBlocsString << " is garbage, defaulting to forming them.";
	}
	Log(LogLevel::Info) << "Form Blocs: " << static_cast<int>(configBlock.formBlocs);
}

void Configuration::parseEconomy(std::istream& theStream)
{
	const auto economyString = commonItems::getString(theStream);
	try
	{
		const auto economy = std::stoi(economyString);
		if (economy >= static_cast<int>(ECONOMY::CivLevel) && economy <= static_cast<int>(ECONOMY::DevPopActual))
			configBlock.economy = static_cast<ECONOMY>(economy);
		else
			Log(LogLevel::Warning) << "Economy option " << economyString << " is unknown, defaulting to westernization.";
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Economy option " << economyString << " is garbage, defaulting to westernization.";
	}
	Log(LogLevel::Info) << "Economy: " << static_cast<int>(configBlock.economy);
}

void Configuration::parsePopulationMultiplier(std::istream& theStream)
{
	const auto populationMultiplierString = commonItems::getString(theStream);
	try
	{
		configBlock.populationMultiplier = std::stod(populationMultiplierString);
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Population multiplier " << populationMultiplierString << " is garbage, defaulting to 1.";
		configBlock.populationMultiplier = 1.0;
	}
	if (!std::isfinite(configBlock.populationMultiplier))
	{
		Log(LogLevel::Warning) << "Population multiplier " << populationMultiplierString << " is not a finite number, defaulting to 1.";
		configBlock.populationMultiplier = 1.0;
	}
	configBlock.populationMultiplier = std::max(configBlock.populationMultiplier, 0.1);
	configBlock.populationMultiplier = std::min(configBlock.populationMultiplier, 10.0);
	Log(LogLevel::Info) << "Population Multiplier: " << configBlock.populationMultiplier;
}

void Configuration::verifyEU5Path()
{
	if (!commonItems::DoesFolderExist(EU5Path))
		throw std::runtime_error("EU5 path " + EU5Path.string() + " does not exist!");
	if (!commonItems::DoesFileExist(EU5Path / "binaries/eu5.exe") && !commonItems::DoesFileExist(EU5Path / "binaries/eu5"))
		throw std::runtime_error(EU5Path.string() + " does not contain Europa Universalis 5!");
	if (!commonItems::DoesFileExist(EU5Path / "game/in_game/map_data/definitions.txt"))
		throw std::runtime_error(EU5Path.string() + " does not appear to be a valid EU5 install!");
	Log(LogLevel::Info) << "\tEU5 install path is " << EU5Path.string();
	EU5Path = EU5Path / "game"; // We're adding "/game/" since all we ever need from now on is in that subdirectory. Mods mirror it.
}

void Configuration::verifyVic3Path()
{
	if (!commonItems::DoesFolderExist(Vic3Path))
		throw std::runtime_error("Vic3 path " + Vic3Path.string() + " does not exist!");
	if (!commonItems::DoesFileExist(Vic3Path / "binaries/victoria3.exe") && !commonItems::DoesFileExist(Vic3Path / "Vic3game") &&
		 !commonItems::DoesFileExist(Vic3Path / "binaries/victoria3"))
		throw std::runtime_error(Vic3Path.string() + " does not contain Victoria 3!");
	if (!commonItems::DoesFileExist(Vic3Path / "game/map_data/provinces.png"))
		throw std::runtime_error(Vic3Path.string() + " does not appear to be a valid Vic3 install!");
	Log(LogLevel::Info) << "\tVic3 install path is " << Vic3Path.string();
	Vic3Path = Vic3Path / "game"; // We're adding "/game/" since all we ever need from now on is in that subdirectory.
}

void Configuration::setOutputName()
{
	if (outputName.empty())
	{
		outputName = EU5SaveGamePath.stem();
	}

	outputName = outputName.filename();
	const auto& u8Name = outputName.u8string();
	auto outputNameString = std::string(u8Name.begin(), u8Name.end());
	outputNameString = replaceCharacter(outputNameString, '-');
	outputNameString = replaceCharacter(outputNameString, ' ');
	outputName = commonItems::normalizeUTF8Path(outputNameString);

	Log(LogLevel::Info) << "Using output name " << outputName.string();
}

bool Configuration::predatesEU5Executable(const std::filesystem::path& file) const
{
	std::error_code errorCode;
	const auto fileTime = std::filesystem::last_write_time(file, errorCode);
	if (errorCode)
		return false;

	// EU5Path already points to game/, the executable sits next to it.
	for (const auto& executable: {EU5Path / "../binaries/eu5.exe", EU5Path / "../binaries/eu5"})
		if (const auto executableTime = std::filesystem::last_write_time(executable, errorCode); !errorCode)
			return fileTime < executableTime;
	return false;
}

void Configuration::verifyEU5Version(const commonItems::ConverterVersion& converterVersion)
{
	// EU5 installations don't say which version they are. Their clausewitz_branch.txt reads caesar/develop, and the exe is 1.0. The game
	// does note its version down in the documents folder, in continue_game.json, every time it saves. After an update that note still holds
	// the old version until the player saves again - and our save may well be someone else's. Since the version is compiled into the exe, a
	// note older than the exe is such a leftover. Updates only go forward, so the leftover still tells us the least the installation can be:
	// if even that is beyond what we support, we stop. Otherwise we ignore it.
	if (const auto continueGame = EU5DocumentsPath / "continue_game.json"; commonItems::DoesFileExist(continueGame))
	{
		EU5Version = GameVersion::extractVersionByStringFromLauncher("rawGameVersion", continueGame);
		if (EU5Version && predatesEU5Executable(continueGame))
		{
			if (!converterVersion.getMaxSource().isLargerishThan(*EU5Version))
			{
				Log(LogLevel::Error) << "EU5 version is at least v" << EU5Version->toShortString() << ", converter requires maximum v"
											<< converterVersion.getMaxSource().toShortString() << "!";
				throw std::runtime_error("Converter vs EU5 installation mismatch!");
			}
			Log(LogLevel::Warning) << "continue_game.json is older than the EU5 executable and doesn't know the current version.";
			EU5Version.reset();
		}
	}
	if (!EU5Version)
	{
		// Without it, we still have the save's own version to go by, and that one is checked when the save loads.
		Log(LogLevel::Info) << "EU5 installation doesn't tell its version. We'll go by the save's.";
		return;
	}

	Log(LogLevel::Info) << "EU5 version: " << EU5Version->toShortString();

	if (converterVersion.getMinSource() > *EU5Version)
	{
		Log(LogLevel::Error) << "EU5 version is v" << EU5Version->toShortString() << ", converter requires minimum v"
									<< converterVersion.getMinSource().toShortString() << "!";
		throw std::runtime_error("Converter vs EU5 installation mismatch!");
	}
	if (!converterVersion.getMaxSource().isLargerishThan(*EU5Version))
	{
		Log(LogLevel::Error) << "EU5 version is v" << EU5Version->toShortString() << ", converter requires maximum v"
									<< converterVersion.getMaxSource().toShortString() << "!";
		throw std::runtime_error("Converter vs EU5 installation mismatch!");
	}
}

void Configuration::verifyVic3Version(const commonItems::ConverterVersion& converterVersion)
{
	Vic3Version = GameVersion::extractVersionFromLauncher(Vic3Path / "../launcher/launcher-settings.json");
	if (!Vic3Version)
	{
		Log(LogLevel::Error) << "Vic3 version could not be determined, proceeding blind!";
		return;
	}

	Log(LogLevel::Info) << "Vic3 version: " << Vic3Version->toShortString();

	if (converterVersion.getMinTarget() > *Vic3Version)
	{
		Log(LogLevel::Error) << "Vic3 version is v" << Vic3Version->toShortString() << ", converter requires minimum v"
									<< converterVersion.getMinTarget().toShortString() << "!";
		throw std::runtime_error("Converter vs Vic3 installation mismatch!");
	}
	if (!converterVersion.getMaxTarget().isLargerishThan(*Vic3Version))
	{
		Log(LogLevel::Error) << "Vic3 version is v" << Vic3Version->toShortString() << ", converter requires maximum v"
									<< converterVersion.getMaxTarget().toShortString() << "!";
		throw std::runtime_error("Converter vs Vic3 installation mismatch!");
	}
}
