#include "BuildingMapper.h"
#include "BuildingMapping.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::BuildingMapper::loadBuildingMappings(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing building mappings.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " buildings and " << rawMappings.size() << " raw materials loaded.";
}

void mappers::BuildingMapper::loadBuildingMappings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::BuildingMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const BuildingMapping newMapping(theStream);
		for (const auto& eu5Building: newMapping.getEU5Buildings())
			mappings[eu5Building].insert(newMapping.getVic3Buildings().begin(), newMapping.getVic3Buildings().end());
		for (const auto& rawMaterial: newMapping.getRawMaterials())
			rawMappings[rawMaterial].insert(newMapping.getVic3Buildings().begin(), newMapping.getVic3Buildings().end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::set<std::string> mappers::BuildingMapper::getVic3Buildings(const std::string& eu5Building) const
{
	if (mappings.contains(eu5Building))
	{
		return mappings.at(eu5Building);
	}

	// Many buildings will not have mappings, this is expected.
	return {};
}

std::set<std::string> mappers::BuildingMapper::getVic3BuildingsForRawMaterial(const std::string& rawMaterial) const
{
	if (const auto& match = rawMappings.find(rawMaterial); match != rawMappings.end())
		return match->second;

	// Salt, beeswax and such have no vic3 home. Expected.
	return {};
}