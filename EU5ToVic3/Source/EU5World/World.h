#ifndef EU5_WORLD_H
#define EU5_WORLD_H
#include "AdvanceLoader/AdvanceLoader.h"
#include "BuildingManager/BuildingManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CharacterManager/DynastyManager.h"
#include "Configuration.h"
#include "ConverterVersion.h"
#include "CountryManager/CountryManager.h"
#include "CountrySetupLoader/CountrySetupLoader.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureManager/CultureManager.h"
#include "DLCLoader/DLCLoader.h"
#include "DatingData.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "GameVersion.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "ModLoader/ModLoader.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "Parser.h"
#include "ProvinceManager/EU5PopManager.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"
#include "ReligionLoader/ReligionLoader.h"
#include "ReligionManager/ReligionManager.h"
#include "WarManager/WarManager.h"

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
	[[nodiscard]] const auto& getCountryManager() const { return countryManager; }
	[[nodiscard]] const auto& getPopManager() const { return popManager; }
	[[nodiscard]] const auto& getCultureManager() const { return cultureManager; }
	[[nodiscard]] const auto& getReligionManager() const { return religionManager; }
	[[nodiscard]] const auto& getCharacterManager() const { return characterManager; }
	[[nodiscard]] const auto& getDiplomacyManager() const { return diplomacyManager; }
	[[nodiscard]] const auto& getWarManager() const { return warManager; }
	[[nodiscard]] const auto& getRegionManager() const { return regionManager; }
	[[nodiscard]] const auto& getDefaultMapParser() const { return defaultMapParser; }
	[[nodiscard]] const auto& getCultureLoader() const { return cultureLoader; }
	[[nodiscard]] const auto& getReligionLoader() const { return religionLoader; }
	[[nodiscard]] const auto& getCountrySetupLoader() const { return countrySetupLoader; }
	[[nodiscard]] const auto& getLocalizationLoader() const { return localizationLoader; }
	[[nodiscard]] const auto& getAdvanceLoader() const { return advanceLoader; }

  private:
	void registerKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
	void verifySave();
	void crosslinkDatabases();
	void countHeads() const;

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
	DLCLoader dlcLoader;
	Mods mods;
	commonItems::ModFilesystem modFS;

	DatingData datingData;
	GameVersion version;

	ProvinceManager provinceManager;
	RegionManager regionManager;
	CountryManager countryManager;
	PopManager popManager;
	BuildingManager buildingManager;
	CultureManager cultureManager;
	ReligionManager religionManager;
	CharacterManager characterManager;
	DynastyManager dynastyManager;
	DiplomacyManager diplomacyManager;
	WarManager warManager;

	DefaultMapParser defaultMapParser;
	NamedColorLoader namedColorLoader;
	CultureLoader cultureLoader;
	ReligionLoader religionLoader;
	CountrySetupLoader countrySetupLoader;
	EU5LocalizationLoader localizationLoader;
	AdvanceLoader advanceLoader;
};
} // namespace EU5

#endif // EU5_WORLD_H
