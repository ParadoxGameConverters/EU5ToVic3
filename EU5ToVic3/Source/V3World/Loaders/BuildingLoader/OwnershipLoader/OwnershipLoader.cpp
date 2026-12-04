#include "OwnershipLoader.h"

void V3::OwnershipLoader::loadOwnership(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << sectorMap.size() << " sectors of investors loaded.";
}

const std::map<std::string, V3::OwnershipData>& V3::OwnershipLoader::getOwnershipsFromBuilding(const std::string& building) const
{
	if (!buildingSectorMap.contains(building) || !sectorMap.contains(buildingSectorMap.at(building)))
	{
		Log(LogLevel::Warning) << "Building: " << building
									  << " has no specified ownership types in configurables/economy/ownership.txt. Consider adding a mapping.";
		static const std::map<std::string, OwnershipData> noOwnerships; // Nobody owns it. Better than a crash.
		return noOwnerships;
	}
	return sectorMap.at(buildingSectorMap.at(building)).getOwnerships();
}

void V3::OwnershipLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& ownershipSectorName, std::istream& theStream) {
		OwnershipSector newOwnershipSector(theStream);
		newOwnershipSector.setName(ownershipSectorName);
		sectorMap.emplace(ownershipSectorName, newOwnershipSector);
		for (const auto& building: newOwnershipSector.getBuildings())
		{
			buildingSectorMap.emplace(building, ownershipSectorName);
		}
	});
}
