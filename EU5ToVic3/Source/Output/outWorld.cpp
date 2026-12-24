#include "outWorld.h"
#include "CommonFunctions.h"
#include "Configuration.h"
#include "ConverterVersion.h"
#include "Log.h"
#include "ModFile.h"
#include "OSCompatibilityLayer.h"
#include "V3World/V3World.h"
#include "outBuildings/outBuildings.h"
#include "outCharacters/outCharacters.h"
#include "outCoAs/outCoAs.h"
#include "outCountries/outCountries.h"
#include "outCultures/outCultures.h"
#include "outDiplomacy/outDiplomacy.h"
#include "outFlagDefinitions/outFlagDefinitions.h"
#include "outLocalizations/outLocalizations.h"
#include "outMetadataFile/outMetadataFile.h"
#include "outMilitary/outMilitary.h"
#include "outPops/outPops.h"
#include "outReligions/outReligions.h"
#include "outSecretGoals/outSecretGoals.h"
#include "outStates/outCommonHistoryStates.h"
#include "outStrategies/outStrategies.h"
#include <filesystem>
#include <stdexcept>

namespace
{
// Replaces any earlier conversion with a fresh copy of the mod template.
void createModFolder(const std::filesystem::path& outputName)
{
	// Delete old conversion
	if (commonItems::DoesFolderExist("output" / outputName))
	{
		Log(LogLevel::Info) << "<< Deleting existing mod folder.";
		if (std::filesystem::remove_all("output" / outputName) == static_cast<std::uintmax_t>(-1))
			throw std::runtime_error("Could not delete existing output/" + outputName.string() + "! Please delete it manually and retry.");
	}
	Log(LogLevel::Progress) << "81 %";

	Log(LogLevel::Info) << "<< Copying Mod Template from blankMod/output to output/" << outputName.string();
	try
	{
		std::filesystem::copy("blankMod/output", "output" / outputName, std::filesystem::copy_options::recursive);
	}
	catch (...)
	{
		throw std::runtime_error("Error copying mod template! Is the output/ folder writable?");
	}
}
} // namespace

void OUT::exportWorld(const Configuration& configuration, const V3::World& world, const commonItems::ConverterVersion& converterVersion)
{
	const auto& outputName = configuration.getOutputName();

	Log(LogLevel::Info) << "---> Le Dump <---";
	std::filesystem::create_directories("output");
	Log(LogLevel::Progress) << "80 %";

	createModFolder(outputName);
	Log(LogLevel::Progress) << "83 %";

	Log(LogLevel::Info) << "<- Crafting .metadata File";
	exportMetadataFile(outputName, converterVersion);
	Log(LogLevel::Progress) << "84 %";

	// Record converter version
	Log(LogLevel::Info) << "<- Writing version";
	exportVersion(outputName, converterVersion);
	Log(LogLevel::Progress) << "85 %";

	// Update bookmark starting dates
	Log(LogLevel::Info) << "<- Updating bookmarks";
	exportBookmark(outputName, world.getStartDate());
	Log(LogLevel::Progress) << "86 %";

	Log(LogLevel::Info) << "<- Dumping common/history/states";
	exportCommonHistoryStates(outputName, world.getClayManager().getStates());
	Log(LogLevel::Progress) << "87 %";

	Log(LogLevel::Info) << "<- Writing Coats of Arms";
	exportCoAs(outputName, world.getFlagCrafter().getCoatsOfArms());
	exportEU5Textures(outputName, world.getFlagCrafter().getEU5TexturesToCopy());
	Log(LogLevel::Progress) << "89 %";

	Log(LogLevel::Info) << "<- Writing Flag Definitions";
	exportFlagDefinitions(outputName, world.getPoliticalManager().getCountries());
	Log(LogLevel::Progress) << "90 %";

	Log(LogLevel::Info) << "<- Writing Localizations";
	exportLocs(outputName, world.getLocalizationManager());
	exportPowerBlocLocs(outputName, world.getPoliticalManager().getPowerBlocs());
	exportColonialRenameLocs(outputName, world.getPoliticalManager().getColonialRenames());
	Log(LogLevel::Progress) << "91 %";

	Log(LogLevel::Info) << "<- Writing Countries";
	exportCommonCountries(outputName, world.getPoliticalManager().getCountries());
	exportHistoryCountries(outputName, world.getPoliticalManager().getCountries());
	exportHistoryPopulations(outputName, world.getPoliticalManager().getCountries());
	exportHistoryTreasuries(outputName, world.getPoliticalManager().getCountries());
	exportStartingLiteracies(outputName, world.getPoliticalManager().getCountries());
	exportReleasables(outputName, world.getPoliticalManager().getCountries());
	exportMajorFormables(outputName, world.getPoliticalManager().getMajorFormables());
	exportColonialRenameDecisions(outputName, world.getPoliticalManager().getColonialRenames());
	Log(LogLevel::Progress) << "92 %";

	Log(LogLevel::Info) << "<- Writing Diplomacy";
	exportDiplomacy(outputName, world.getPoliticalManager());
	Log(LogLevel::Progress) << "93 %";

	Log(LogLevel::Info) << "<- Writing AI Strategies";
	exportStrategies(outputName, world.getPoliticalManager().getCountries());
	exportSecretGoals(outputName, world.getPoliticalManager().getCountries());
	exportMilitaryFormations(outputName, world.getMilitaryManager().getFormations());
	Log(LogLevel::Progress) << "94 %";

	Log(LogLevel::Info) << "<- Writing Culture Definitions";
	exportCultures(outputName, world.getCultureMapper().getV3CultureDefinitions());
	Log(LogLevel::Progress) << "95 %";

	Log(LogLevel::Info) << "<- Writing Religion Definitions";
	exportReligions(outputName, world.getReligionMapper().getV3ReligionDefinitions());
	Log(LogLevel::Progress) << "96 %";

	Log(LogLevel::Info) << "<- Writing Characters";
	exportCharacters(outputName, world.getPoliticalManager().getCountries());
	Log(LogLevel::Progress) << "97 %";

	Log(LogLevel::Info) << "<- Writing Pops";
	exportPops(outputName, world.getClayManager().getStates());
	Log(LogLevel::Progress) << "98 %";

	Log(LogLevel::Info) << "<- Writing Buildings";
	exportBuildings(outputName, world.getClayManager().getStates());
	Log(LogLevel::Progress) << "99 %";
}

void OUT::exportVersion(const std::filesystem::path& outputName, const commonItems::ConverterVersion& converterVersion)
{
	auto output = helpers::createModFile(outputName, "eu5tovic3_version.txt");
	output << converterVersion;
	output.close();
}

void OUT::outBookmark(std::ostream& output, const date& startDate)
{
	output << "NGame = { START_DATE = \"" << startDate << "\" }\n";
}

void OUT::exportBookmark(const std::filesystem::path& outputName, const date& startDate)
{
	auto output = helpers::createScriptFile(outputName, "common/defines/99_converter_defines.txt");
	outBookmark(output, startDate);
	output.close();
}
