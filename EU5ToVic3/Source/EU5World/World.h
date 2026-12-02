#ifndef EU5_WORLD_H
#define EU5_WORLD_H
#include "Configuration.h"
#include "ConverterVersion.h"
#include "DatingData.h"
#include "GameVersion.h"
#include "ModLoader/ModFilesystem.h"
#include "ModLoader/ModLoader.h"
#include "Parser.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"

namespace EU5
{
class World: commonItems::parser
{
  public:
	World(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);

	// V3World inputs

	[[nodiscard]] const auto& getDatingData() const { return datingData; }
	[[nodiscard]] const auto& getEU5ModFS() const { return modFS; }
	[[nodiscard]] const auto& getProvinceManager() const { return provinceManager; }
	[[nodiscard]] const auto& getRegionManager() const { return regionManager; }

  private:
	void registerKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
	void verifySave();

	parser metaPreParser;
	parser metaParser;
	parser compatibilityParser;

	struct saveData
	{
		bool parsedMeta = false;
		std::string metadata;
		std::string gamestate;
		std::filesystem::path path;
	} saveGame;

	std::filesystem::path EU5Path;
	Mods mods;
	commonItems::ModFilesystem modFS;

	DatingData datingData;
	GameVersion version;

	ProvinceManager provinceManager;
	RegionManager regionManager;
};
} // namespace EU5

#endif // EU5_WORLD_H
