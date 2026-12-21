#ifndef CLAY_MANAGER_H
#define CLAY_MANAGER_H
#include "ClayMapTypedefs.h"
#include "CoastalMapper/CoastalMapper.h"
#include "Loaders/HarborLoader/HarborLoader.h"
#include "ModLoader/ModFilesystem.h"
#include <set>
#include <string>
#include <vector>

namespace EU5
{
class ProvinceManager;
}
namespace mappers
{
class CountryMapper;
class ProvinceMapper;
} // namespace mappers
namespace V3
{
class Country;
class Chunk;
class SubState;
class State;
class SuperRegion;
class Region;
class GeographicRegion;
class VanillaStateEntry;
class PoliticalManager;
class PopManager;
class SubStatePops;
class ClayManager
{
  public:
	ClayManager() = default;

	void initializeVanillaStates(const commonItems::ModFilesystem& modFS);
	void loadTerrainsIntoProvinces(const commonItems::ModFilesystem& modFS);
	void initializeSuperRegions(const commonItems::ModFilesystem& modFS);
	void loadStatesIntoSuperRegions();
	void generateChunks(const mappers::ProvinceMapper& provinceMapper, const EU5::ProvinceManager& provinceManager);
	void unDisputeChunkOwnership(const SourceOwners& sourceCountries);
	void splitChunksIntoSubStates();
	void assignSubStateOwnership(const std::map<std::string, std::shared_ptr<Country>>& countries, const mappers::CountryMapper& countryMapper);
	void injectVanillaSubStates(const commonItems::ModFilesystem& vanillaFS,
		 const commonItems::ModFilesystem& dwFS,
		 const PoliticalManager& politicalManager,
		 const PopManager& popManager);
	void shoveRemainingProvincesIntoSubStates();
	void transferUnownedPeople(); // Save population only: EU5 people of unowned land go to whoever vanilla or DW put there.
	void squashAllSubStates(const PoliticalManager& politicalManager);
	void redistributeResourcesAndLandshares(int splitStatePrimeLandWeight);
	void addSubState(const std::shared_ptr<SubState>& subState) { substates.emplace_back(subState); }
	void loadAdjacencies(const std::filesystem::path& filePath);
	void designatePortSites(const std::map<std::string, std::shared_ptr<Country>>& countries) const;
	void loadHarbors(const commonItems::ModFilesystem& modFS) { harborLoader.loadHarbors(modFS); }
	void loadHarbors(std::istream& theStream) { harborLoader.loadHarbors(theStream); }
	// Vic3 sends a country's armies in a strategic region to sea from a harbor there (common/travel_network/naval_network.txt). Countries
	// holding coast in a strategic region but no harbor take one from a neighbor in the same state, who keeps another.
	void shareHarbors(const std::map<std::string, std::shared_ptr<Country>>& countries) const;

	[[nodiscard]] const auto& getStates() const { return states; }
	[[nodiscard]] const auto& getSuperRegions() const { return superRegions; }
	[[nodiscard]] const auto& getGeographicRegions() const { return geographicRegions; }
	[[nodiscard]] const auto& getChunks() const { return chunks; }
	[[nodiscard]] const auto& getSubStates() const { return substates; }
	[[nodiscard]] const auto& getUnownedSubStates() const { return unownedSubStates; }

	/* Region names in configurables can be anything: a state, a strategic region, a geographic region (by full key or short_key),
	 * a pre-1.9 strategic region name that now lives on as geographic_region_x_old, or a superregion (strategic_regions file).
	 * We try them in that order, first match wins: state -> strategic region -> geographic region -> short_key -> legacy alias
	 * (region_x and x both try geographic_region_x_old, then geographic_region_x, then region_x) -> superregion. */
	[[nodiscard]] std::optional<std::string> resolveRegionName(const std::string& regionName) const;
	[[nodiscard]] bool regionIsValid(const std::string& region) const;
	[[nodiscard]] bool stateIsInRegion(const std::string& state, const std::string& region) const;
	[[nodiscard]] std::optional<std::string> getHistoricalCapitalState(const std::string& eu5tag) const;
	[[nodiscard]] std::shared_ptr<SuperRegion> getParentSuperRegion(const std::string& regionName) const;
	[[nodiscard]] std::optional<std::string> getParentRegionName(const std::string& stateName) const;
	// The live strategic region, not the classic-sized one. Military formations want these for headquarters.
	[[nodiscard]] std::optional<std::string> getStrategicRegionName(const std::string& stateName) const;
	[[nodiscard]] std::set<std::string> getStateNamesForRegion(const std::string& regionName) const;

	[[nodiscard]] std::optional<std::string> getProvinceOwnerTag(const std::string& provinceID) const;
	[[nodiscard]] std::set<std::string> getStateProvinceIDs(const std::string& stateName) const;
	[[nodiscard]] std::optional<std::string> getProvinceStateName(const std::string& provinceID) const;

	// Groups substates into landmasses: substates that touch over land, directly or through other substates of the same group.
	[[nodiscard]] std::vector<std::vector<std::shared_ptr<SubState>>> getLandmasses(const std::vector<std::shared_ptr<SubState>>& subStates) const;
	[[nodiscard]] std::set<std::string> getProvinceNeighbors(const std::string& provinceID) const { return coastalMapper.getAdjacencies(provinceID); }

	void filterInvalidClaims(const PoliticalManager& politicalManager) const;

  private:
	static void addChunkSourceLocations(Chunk& chunk,
		 const std::vector<std::string>& eu5LocationNames,
		 const EU5::ProvinceManager& provinceManager,
		 std::set<std::string>& processedEU5Locations);
	void addChunkProvinces(Chunk& chunk, const std::vector<std::string>& v3provinceIDs, std::set<std::string>& processedV3IDs) const;
	static void assignMappedOwner(const std::shared_ptr<SubState>& substate,
		 const std::string& eu5tag,
		 const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const mappers::CountryMapper& countryMapper,
		 std::vector<std::shared_ptr<SubState>>& filteredSubstates);
	static void linkOtherCores(const std::shared_ptr<SubState>& substate,
		 const std::string& eu5tag,
		 const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const mappers::CountryMapper& countryMapper);
	void dropVanillaPeople(int& counter, int& emptyCounter) const;
	static void spreadParkedPeople(const std::shared_ptr<SubState>& parkedSubState, double& people);
	[[nodiscard]] static bool isOwnerOfUse(const std::shared_ptr<Country>& owner,
		 const std::string& ownerTag,
		 const PoliticalManager& politicalManager,
		 bool fromDW);
	[[nodiscard]] static ProvinceMap getAvailableProvinces(const State& homeState, const std::set<std::string>& provinceIDs);
	[[nodiscard]] static TagSubStates sortSubStatesByOwner(const std::string& stateName, const State& state);
	[[nodiscard]] static std::shared_ptr<SubState> pickPortSite(const std::vector<std::shared_ptr<SubState>>& landmass, int& coastalCounter);
	[[nodiscard]] std::vector<std::shared_ptr<SubState>> chunkToSubStatesTransferFunction(const std::shared_ptr<Chunk>& chunk) const;
	[[nodiscard]] StateToProvinceMap sortChunkProvincesIntoStates(const std::shared_ptr<Chunk>& chunk) const;
	[[nodiscard]] std::vector<std::shared_ptr<SubState>> buildSubStates(const StateToProvinceMap& stateProvinceMap) const;
	[[nodiscard]] int importVanillaSubStates(const std::string& stateName,
		 const VanillaStateEntry& entry,
		 const PoliticalManager& politicalManager,
		 const PopManager& popManager,
		 bool fromDW);
	void makeSubStateFromProvinces(const std::string& stateName, const ProvinceMap& unassignedProvinces);
	[[nodiscard]] static SubStatePops prepareInjectedSubStatePops(const std::shared_ptr<SubState>& subState,
		 double subStateRatio,
		 const PopManager& popManager,
		 bool fromDW);
	[[nodiscard]] static std::shared_ptr<SubState> squashSubStates(const std::vector<std::shared_ptr<SubState>>& subStates);
	[[nodiscard]] static bool hasPeople(const SubState& subState);
	static double takeInPeople(const SubState& parkedSubState, SubState& subState, double share);
	void loadStatesIntoGeographicRegions();
	void catalogueRegionNames();
	void catalogueLegacyRegionNames();
	void registerRegionName(const std::string& name, const std::string& canonicalName, const std::set<std::string>& stateNames);
	[[nodiscard]] static std::set<std::string> getStateNames(const std::map<std::string, std::shared_ptr<State>>& theStates);
	[[nodiscard]] static std::optional<std::string> stripPrefix(const std::string& name, const std::string& prefix);
	void catalogueParentRegions();
	[[nodiscard]] bool holdsHarbor(const SubState& subState) const;
	[[nodiscard]] static bool holdsCoast(const SubState& subState);
	[[nodiscard]] bool takeHarborFromNeighbor(const std::vector<std::shared_ptr<SubState>>& holdings) const;
	[[nodiscard]] bool takeHarborFrom(SubState& subState, SubState& neighbor, const std::set<std::string>& ourProvinces) const;

	std::map<std::string, std::shared_ptr<State>> states;								 // geographical entities
	std::map<std::string, std::shared_ptr<SuperRegion>> superRegions;				 // geographical entities
	std::map<std::string, std::shared_ptr<GeographicRegion>> geographicRegions; // geographical entities, these overlap freely
	std::map<std::string, std::string> regionNames;										 // any name we accept -> state/region/superregion it stands for
	std::map<std::string, std::set<std::string>> regionStateNames;					 // state/region/superregion -> states inside
	std::map<std::string, std::shared_ptr<SuperRegion>> stateSuperRegions;		 // state -> its superregion
	std::map<std::string, std::string> parentRegionNames;								 // state -> its classic-sized region
	std::map<std::string, std::string> strategicRegionNames;							 // state -> its live strategic region
	std::map<std::string, std::shared_ptr<State>> provincesToStates;				 // handy map for quickly referencing states;
	std::map<int, std::string> stateIDs;													 // handy!

	std::vector<std::shared_ptr<Chunk>> chunks;					// political entities
	std::vector<std::shared_ptr<SubState>> substates;			// political entities
	std::vector<std::shared_ptr<SubState>> unownedSubStates; // EU5 land nobody owned, parked with its people until someone takes it in.

	mappers::CoastalMapper coastalMapper;
	HarborLoader harborLoader;
};
} // namespace V3
#endif // CLAY_MANAGER_H
