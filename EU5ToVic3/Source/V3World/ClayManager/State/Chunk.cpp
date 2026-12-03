#include "Chunk.h"
#include "ProvinceManager/EU5Location.h"
#include "SubState.h"
#include <algorithm>
#include <numeric>
#include <ranges>

void V3::Chunk::addSourceProvinceData(const EU5::Location& sourceLocation, double weight)
{
	SourceProvinceData data;
	data.name = sourceLocation.getName();
	data.owner = sourceLocation.getOwnerTag();
	data.weight = sourceLocation.getLocationWeight();
	data.pops = sourceLocation.getPops();
	data.buildings = sourceLocation.getBuildings();
	data.buildingLevels = sourceLocation.getBuildingLevels();
	data.rawMaterial = sourceLocation.getRawMaterial();
	data.rank = sourceLocation.getRank();
	data.development = sourceLocation.getDevelopment();
	data.cores = sourceLocation.getCores();
	data.sea = sourceLocation.isSea();
	data.eu5Capitals = sourceLocation.getCapitals();

	// Unlike EU4ToVic3's popratios we do NOT apply weight to pops here. A location maps into a single chunk in its entirety, so
	// all of its people belong to this chunk, no matter how many other locations share the link. Weight decides ownership; pops get
	// scaled only when the chunk is split across states.

	weightedSourceProvinceData.emplace_back(data, weight);
}

std::map<std::string, double> V3::Chunk::calcOwnerWeights() const
{
	std::map<std::string, double> ownerWeights; // ownerTag, total location weight
	for (const auto& [sourceProvinceData, weight]: weightedSourceProvinceData)
	{
		const auto& sourceTag = sourceProvinceData.owner;
		if (sourceTag.empty())
			continue; // not relevant source - wasteland etc.
		if (ownerWeights.contains(sourceTag))
			ownerWeights.at(sourceTag) += weight; // this is RAW location weight - population (or development).
		else
			ownerWeights.emplace(sourceTag, weight);
	}
	return ownerWeights;
}

std::set<std::string> V3::Chunk::getKnownCapitals() const
{
	std::set<std::string> capitals;
	for (const auto& wspd: weightedSourceProvinceData | std::views::keys)
		capitals.insert(wspd.eu5Capitals.begin(), wspd.eu5Capitals.end());
	return capitals;
}

bool V3::Chunk::isSea() const
{
	return std::ranges::any_of(weightedSourceProvinceData.begin(), weightedSourceProvinceData.end(), [](const auto& sourceProvince) {
		return sourceProvince.first.sea;
	});
}

double V3::Chunk::getTotalSourceProvinceWeight() const
{
	if (weightedSourceProvinceData.empty())
		return 0;

	const double totalWeight =
		 std::accumulate(weightedSourceProvinceData.begin(), weightedSourceProvinceData.end(), 0.0, [](double sum, const auto& sourceData) {
			 return sum + sourceData.first.weight;
		 });

	// This is important. We're averaging the total weight of our source provinces - right here. If by any chance in the future we want to add them together
	// or use some other function, alter this.

	return totalWeight / static_cast<double>(weightedSourceProvinceData.size());
}
