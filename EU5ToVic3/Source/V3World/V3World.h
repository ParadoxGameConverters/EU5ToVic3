#ifndef V3_WORLD_H
#define V3_WORLD_H
#include "ClayManager/ClayManager.h"
#include "Configuration.h"
#include "CountryMapper/CountryMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "DatingData.h"
#include "FlagCrafter/FlagCrafter.h"
#include "Loaders/DefinesLoader/Vic3DefinesLoader.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "NamedColors/NamedColors.h"
#include "PoliticalManager/PoliticalManager.h"
#include "PopManager/PopManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "ReligionMapper/ReligionMapper.h"

/* EU4ToVic3 also carried an EconomyManager here. It waits on EU5 mappers that don't exist yet (buildings), so it'll join when there's
 * something to feed it. */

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
	[[nodiscard]] const auto& getDatingData() const { return datingData; }
	[[nodiscard]] const auto& getVanillaLocalizations() const { return vanillaLocalizationLoader; }
	[[nodiscard]] const auto& getFlagCrafter() const { return flagCrafter; }

  private:
	void primeLaFabricaDeColor(const Configuration& configuration);

	std::filesystem::path V3Path;
	Configuration::ConfigBlock configBlock;
	DatingData datingData;

	ClayManager clayManager;
	PoliticalManager politicalManager;
	PopManager popManager;
	FlagCrafter flagCrafter;
	LocalizationLoader localizationLoader;
	LocalizationLoader vanillaLocalizationLoader;
	Vic3DefinesLoader definesLoader;

	mappers::ProvinceMapper provinceMapper;
	mappers::ReligionMapper religionMapper;
	mappers::CultureMapper cultureMapper;
	mappers::NamedColors namedColors;
	std::shared_ptr<mappers::CountryMapper> countryMapper;
};

} // namespace V3

#endif // V3_WORLD_H
