#include "DLCLoader.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"

void EU5::DLCLoader::loadDLCs(const std::filesystem::path& EU5Path)
{
	const auto dlcFolder = EU5Path / "dlc";
	if (!commonItems::DoesFolderExist(dlcFolder))
	{
		Log(LogLevel::Info) << "<> No DLC folder at " << dlcFolder.string() << ". Base game it is.";
		return;
	}

	// GetAllSubfolders hands them over sorted, so D000_shared goes in before D009_across_the_pillars, same as in the game.
	for (const auto& dlcName: commonItems::GetAllSubfolders(dlcFolder))
	{
		const auto dlcPath = dlcFolder / dlcName;
		if (!commonItems::DoesFolderExist(dlcPath / "in_game") && !commonItems::DoesFolderExist(dlcPath / "main_menu"))
			continue; // music, sound, loading screens. Nothing for us.
		dlcs.emplace_back(Mod(dlcName.string(), dlcPath));
	}

	Log(LogLevel::Info) << "<> " << dlcs.size() << " DLCs with game content found.";
}
