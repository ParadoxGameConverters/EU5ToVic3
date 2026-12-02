#ifndef EU5_WORLD_H
#define EU5_WORLD_H
#include "Configuration.h"
#include "ConverterVersion.h"
#include "CountrySetupLoader/CountrySetupLoader.h"
#include "CultureLoader/CultureLoader.h"
#include "DatingData.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "GameVersion.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "ModLoader/ModLoader.h"
#include "NamedColorLoader/NamedColorLoader.h"
#include "Parser.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"
#include "ReligionLoader/ReligionLoader.h"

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
	[[nodiscard]] const auto& getDefaultMapParser() const { return defaultMapParser; }
	[[nodiscard]] const auto& getCultureLoader() const { return cultureLoader; }
	[[nodiscard]] const auto& getReligionLoader() const { return religionLoader; }
	[[nodiscard]] const auto& getCountrySetupLoader() const { return countrySetupLoader; }
	[[nodiscard]] const auto& getLocalizationLoader() const { return localizationLoader; }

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

	DefaultMapParser defaultMapParser;
	NamedColorLoader namedColorLoader;
	CultureLoader cultureLoader;
	ReligionLoader religionLoader;
	CountrySetupLoader countrySetupLoader;
	EU5LocalizationLoader localizationLoader;
};
} // namespace EU5

#endif // EU5_WORLD_H
