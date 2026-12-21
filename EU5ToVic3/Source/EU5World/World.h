#ifndef EU5_WORLD_H
#define EU5_WORLD_H
#include "AdvanceLoader/AdvanceLoader.h"
#include "BuildingManager/BuildingManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CharacterManager/DynastyManager.h"
#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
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
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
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
#include "UnitManager/SubunitManager.h"
#include "UnitTypeLoader/UnitTypeLoader.h"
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
	[[nodiscard]] const auto& getInternationalOrganizationManager() const { return organizationManager; }
	[[nodiscard]] const auto& getWarManager() const { return warManager; }
	[[nodiscard]] const auto& getSubunitManager() const { return subunitManager; }
	[[nodiscard]] const auto& getRegionManager() const { return regionManager; }
	[[nodiscard]] const auto& getDefaultMapParser() const { return defaultMapParser; }
	[[nodiscard]] const auto& getCultureLoader() const { return cultureLoader; }
	[[nodiscard]] const auto& getReligionLoader() const { return religionLoader; }
	[[nodiscard]] const auto& getCountrySetupLoader() const { return countrySetupLoader; }
	[[nodiscard]] const auto& getUnitTypeLoader() const { return unitTypeLoader; }
	[[nodiscard]] const auto& getLocalizationLoader() const { return localizationLoader; }
	[[nodiscard]] const auto& getAdvanceLoader() const { return advanceLoader; }
	[[nodiscard]] const auto& getNamedColorLoader() const { return namedColorLoader; }
	[[nodiscard]] const auto& getCoatOfArmsLoader() const { return coatOfArmsLoader; }
	[[nodiscard]] const auto& getFlagDefinitionLoader() const { return flagDefinitionLoader; }
	[[nodiscard]] const auto& getCurrentAge() const { return currentAge; } // age_1_traditions .. age_6_revolutions
	[[nodiscard]] std::string getHREmperor() const;
	// The Empire counts as decentralized until the emperor's crown is made hereditary (erbkaisertum_policy).
	[[nodiscard]] bool isHREDecentralized() const;
	[[nodiscard]] std::map<std::string, std::string> getHRELocalizations() const; // language -> what EU5 calls the Empire there

  private:
	void importSave(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
	void buildModFilesystem();
	void bootLoaders();
	void mergeNations();
	void cleanUpColonies(const Configuration& theConfiguration);
	void registerKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
	void registerMetaKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
	void registerGamestateKeys();
	void verifySave();
	void verifySaveVersion(const Configuration& theConfiguration, const commonItems::ConverterVersion& converterVersion) const;
	void locateUsedMods(std::istream& theStream, const Configuration& theConfiguration);
	[[nodiscard]] static std::vector<std::filesystem::path> findModFolders(const Configuration& theConfiguration);
	void registerLocations(std::istream& theStream);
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
		std::string coatsOfArms; // the save's own coat_of_arms block, held until the installation's coats are in.
		std::filesystem::path path;
	} saveGame;

	std::filesystem::path EU5Path;
	DLCLoader dlcLoader;
	Mods mods;
	commonItems::ModFilesystem modFS;

	DatingData datingData;
	GameVersion version;
	std::string currentAge;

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
	InternationalOrganizationManager organizationManager;
	WarManager warManager;
	SubunitManager subunitManager;

	DefaultMapParser defaultMapParser;
	NamedColorLoader namedColorLoader;
	CultureLoader cultureLoader;
	ReligionLoader religionLoader;
	CountrySetupLoader countrySetupLoader;
	UnitTypeLoader unitTypeLoader;
	EU5LocalizationLoader localizationLoader;
	AdvanceLoader advanceLoader;
	CoatOfArmsLoader coatOfArmsLoader;
	FlagDefinitionLoader flagDefinitionLoader;
};
} // namespace EU5

#endif // EU5_WORLD_H
