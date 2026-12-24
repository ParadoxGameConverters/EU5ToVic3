#ifndef V3_WORLD_H
#define V3_WORLD_H
#include "ClayManager/ClayManager.h"
#include "Configuration.h"
#include "CountryMapper/CountryMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "DatingData.h"
#include "EconomyManager/EconomyManager.h"
#include "FlagCrafter/FlagCrafter.h"
#include "Loaders/DefinesLoader/Vic3DefinesLoader.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "LocalizationManager/LocalizationManager.h"
#include "MilitaryManager/MilitaryManager.h"
#include "NamedColors/NamedColors.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionMapper/ReligionMapper.h"
#include "UnitTypeMapper/UnitTypeMapper.h"

namespace EU5
{
class World;
}

namespace V3
{
class World
{
  public:
	World(const Configuration& configuration, const EU5::World& sourceWorld);

	[[nodiscard]] const auto& getClayManager() const { return clayManager; }
	[[nodiscard]] const auto& getPoliticalManager() const { return politicalManager; }
	[[nodiscard]] const auto& getCultureMapper() const { return cultureMapper; }
	[[nodiscard]] const auto& getReligionMapper() const { return religionMapper; }
	[[nodiscard]] const auto& getLocalizationManager() const { return localizationManager; }
	[[nodiscard]] const auto& getStartDate() const { return datingData.getVic3StartDate(configBlock.startDate); }
	[[nodiscard]] const auto& getFlagCrafter() const { return flagCrafter; }
	[[nodiscard]] const auto& getMilitaryManager() const { return militaryManager; }

  private:
	// The conversion's phases, in the order the constructor runs them.
	void loadMappersAndRules(const Configuration& configuration,
		 const EU5::World& sourceWorld,
		 const commonItems::ModFilesystem& vanillaFS,
		 const commonItems::ModFilesystem& dwFS,
		 const commonItems::ModFilesystem& allFS,
		 const commonItems::ModFilesystem& blankModFS);
	void loadPoliticalRules(const commonItems::ModFilesystem& allFS);
	void consolidateWorld(const EU5::World& sourceWorld);
	void createSubStatesAndCountries(const EU5::World& sourceWorld, const commonItems::ModFilesystem& vanillaFS, const commonItems::ModFilesystem& dwFS);
	void convertPolitics(const EU5::World& sourceWorld);
	void convertCharactersAndFlags(const EU5::World& sourceWorld, const commonItems::ModFilesystem& allFS);
	void fitCountriesToTheWorld(const EU5::World& sourceWorld);
	void buildEconomy();
	void localize();
	void primeLaFabricaDeColor(const commonItems::ModFilesystem& modFS);

	std::filesystem::path V3Path;
	Configuration::ConfigBlock configBlock;
	DatingData datingData;

	ClayManager clayManager;
	PoliticalManager politicalManager;
	PopManager popManager;
	EconomyManager economyManager;
	MilitaryManager militaryManager;
	FlagCrafter flagCrafter;
	LocalizationManager localizationManager;
	LocalizationLoader localizationLoader;
	LocalizationLoader vanillaLocalizationLoader;
	std::shared_ptr<helpers::LocKeyRegistry> locKeyRegistry = std::make_shared<helpers::LocKeyRegistry>();
	Vic3DefinesLoader definesLoader;

	mappers::ProvinceMapper provinceMapper;
	mappers::ReligionMapper religionMapper;
	mappers::CultureMapper cultureMapper;
	mappers::NamedColors namedColors;
	mappers::UnitTypeMapper unitTypeMapper;
	std::shared_ptr<mappers::CountryMapper> countryMapper;
};

} // namespace V3

#endif // V3_WORLD_H
