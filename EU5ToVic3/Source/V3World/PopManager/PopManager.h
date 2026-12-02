#ifndef POP_MANAGER_H
#define POP_MANAGER_H
#include "Configuration.h"
#include "MinorityPopMapper/MinorityPopMapper.h"
#include "ModLoader/ModFilesystem.h"
#include "Pops/StatePops.h"
#include "SlaveCultureMapper/SlaveCultureMapper.h"
#include <map>
#include <memory>
#include <string>

/* PopManager decides how many people live where.
 *
 * EU4ToVic3 had no people to work with, so it took vanilla Vic3 populations and reshaped them by EU4 development (pop shaping).
 * EU5 has actual pops, so we offer two ways (Configuration::POPULATION):
 *  - Save (default): EU5 pops as they are. Every substate gets the pops of the locations that map into it, a location split across
 *    several states leaving a share in each proportional to the provinces each got. Same culture/religion/type pops are merged.
 *  - Vanilla: vanilla Vic3 state population in absolute numbers, recolored with the cultures and religions of the EU5 people living there.
 * Either way, land EU5 knows nothing about (shoved substates) gets Decentralized World pops, and imported vanilla substates keep theirs.
 */

namespace EU5
{
class CultureLoader;
class ReligionLoader;
} // namespace EU5
namespace mappers
{
struct CultureDef;
class CultureMapper;
class ReligionMapper;
} // namespace mappers
namespace V3
{
class ClayManager;
class SubState;
class State;
class PoliticalManager;
class PopManager
{
  public:
	PopManager() = default;

	void initializeVanillaPops(const commonItems::ModFilesystem& modFS, double populationMultiplier);
	void initializeDWPops(const commonItems::ModFilesystem& modFS, double populationMultiplier);
	void convertDemographics(const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader) const;
	void generatePops(const ClayManager& clayManager, Configuration::POPULATION population, double populationMultiplier);
	void applyHomeLands(const ClayManager& clayManager) const;
	void loadMinorityPopRules(const std::filesystem::path& filePath);
	void loadSlaveCultureRules(const std::filesystem::path& filePath);
	void injectReligionsIntoVanillaPops(const std::map<std::string, mappers::CultureDef>& cultureDefs);
	void injectReligionsIntoDWPops(const std::map<std::string, mappers::CultureDef>& cultureDefs);
	void liberateSlaves(const PoliticalManager& politicalManager) const;
	void alterSlaveCultures(const PoliticalManager& politicalManager,
		 const ClayManager& clayManager,
		 const std::map<std::string, mappers::CultureDef>& cultureDefs) const;

	[[nodiscard]] std::string getDominantVanillaCulture(const std::string& stateName) const;
	[[nodiscard]] std::string getDominantVanillaReligion(const std::string& stateName) const;
	[[nodiscard]] std::string getDominantDWCulture(const std::string& stateName) const;
	[[nodiscard]] std::string getDominantDWReligion(const std::string& stateName) const;
	[[nodiscard]] std::optional<SubStatePops> getVanillaSubStatePops(const std::string& stateName, const std::string& ownerTag) const;
	[[nodiscard]] std::optional<SubStatePops> getDWSubStatePops(const std::string& stateName, const std::string& ownerTag) const;

  private:
	void generatePopsForShovedSubStates(const std::shared_ptr<State>& state, int unassignedPopCount, int unassignedProvinceCount) const;
	void generatePopsForNormalSubStates(const std::shared_ptr<State>& state, int unassignedPopCount, int unassignedSlavePopCount) const;
	void generatePopsForSaveSubStates(const std::shared_ptr<State>& state, double populationMultiplier) const;
	[[nodiscard]] int generatePopCountForShovedSubState(const std::shared_ptr<SubState>& subState, int unassignedPopCount, int unassignedProvinces) const;
	[[nodiscard]] int generatePopCountForNormalSubState(const std::shared_ptr<SubState>& subState, int unassignedPopCount) const;
	void generateShovedPops(const std::shared_ptr<State>& state) const;
	void generateVanillaPops(const std::shared_ptr<State>& state) const;
	void filterVanillaMinorityStatePops();
	[[nodiscard]] std::vector<Pop> generateMinorityPops(const std::string& stateName,
		 double neededPopSizeTotal,
		 const std::optional<std::string>& dominantCulture,
		 const std::optional<std::string>& dominantReligion) const;
	[[nodiscard]] static std::map<std::string, StatePops> injectReligionsIntoPops(const std::map<std::string, mappers::CultureDef>& cultureDefs,
		 const std::map<std::string, StatePops>& pops);
	[[nodiscard]] std::string getDefaultCulture(const std::string& stateName) const;
	[[nodiscard]] std::string getDefaultReligion(const std::string& stateName) const;

	std::map<std::string, StatePops> vanillaStatePops;			  // state, StatePops
	std::map<std::string, StatePops> vanillaMinorityStatePops; // state, StatePops
	std::map<std::string, StatePops> dwStatePops;				  // decentralized world - used for shoved and imported states only!

	mappers::MinorityPopMapper minorityPopMapper;
	mappers::SlaveCultureMapper slaveCultureMapper;
};
} // namespace V3
#endif // POP_MANAGER_H
