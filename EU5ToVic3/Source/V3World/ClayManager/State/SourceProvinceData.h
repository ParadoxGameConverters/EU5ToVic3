#ifndef V3_SOURCE_PROVINCE_DATA_H
#define V3_SOURCE_PROVINCE_DATA_H
#include "ProvinceManager/EU5Pop.h"
#include <map>
#include <set>
#include <string>
#include <vector>

/* This data is transferred from eu5 locations to v3 chunks, then passed along to v3 substates and then processed there.
 *
 * EU4ToVic3 carried popRatios (demographics reconstructed from province history), an investmentFactor (pop shaping) and a
 * territorialCore flag here. EU5 has actual pops, so we carry those instead, and the pop shaping machinery is gone entirely.
 */

namespace V3
{
struct SourceProvinceData
{
	std::string name;	 // eu5 location name, for warnings.
	std::string owner; // eu5 tag
	double weight = 0; // absolute location weight - population, or development if there are no people.
	std::vector<EU5::Pop> pops;
	std::set<std::string> buildings;
	std::map<std::string, int> buildingLevels; // eu5 building type -> levels, for the economy.
	std::string rawMaterial;						 // the location's RGO good: wheat, iron, fish...
	std::string rank;									 // rural_settlement, town, city, megalopolis
	double development = 0;
	std::set<std::string> cores;
	bool sea = false;
	std::set<std::string> eu5Capitals;
};

} // namespace V3

#endif // V3_SOURCE_PROVINCE_DATA_H
