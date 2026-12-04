#ifndef EU5_DLC_LOADER_H
#define EU5_DLC_LOADER_H
#include "ModLoader/ModLoader.h"
#include <filesystem>

/* EU5 ships DLC script as loose folders: game/dlc/D009_across_the_pillars/in_game/common/advances, .../subject_types, .../main_menu/localization
 * and so on, mirroring game/ itself. The game reads them as if they were part of the base game. We do the same: every installed DLC that
 * has an in_game or main_menu folder becomes a layer of the EU5 ModFilesystem, below any actual mods, in folder order (D000, D008...).
 *
 * We take everything that's installed, not only what the save had enabled. A DLC we don't need only adds definitions nobody asks for,
 * while a DLC we skip makes its advances, subject types and the like unknown to us.
 *
 * Vic3 has game/dlc too, but there it's only gfx, music and sound. All Vic3 DLC script lives in game/common behind has_dlc_feature, so the
 * Vic3 side needs nothing of the sort.
 */

namespace EU5
{
class DLCLoader
{
  public:
	DLCLoader() = default;

	void loadDLCs(const std::filesystem::path& EU5Path); // EU5Path is the game/ folder.

	[[nodiscard]] const auto& getDLCs() const { return dlcs; }

  private:
	Mods dlcs;
};
} // namespace EU5

#endif // EU5_DLC_LOADER_H
