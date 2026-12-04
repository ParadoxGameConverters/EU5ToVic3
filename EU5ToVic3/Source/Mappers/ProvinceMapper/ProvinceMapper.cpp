#include "ProvinceMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ProvinceMapping.h"

void mappers::ProvinceMapper::loadProvinceMappings(const std::filesystem::path& fileName)
{
	Log(LogLevel::Info) << "-> Parsing province mapping rules.";
	registerKeys();
	parseFile(fileName);
	clearRegisteredKeywords();
	createMappings();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::ProvinceMapper::loadProvinceMappings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	createMappings();
}

void mappers::ProvinceMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		// We support only a single, current version, so eu4-vic2 style multiple versions
		// have been cut (for now). There should only be a single, some.name={} block inside province_mappings.txt
		if (mappings.empty())
		{
			mappings = ProvinceMappingsVersion(theStream).getMappings();
		}
		else
		{
			commonItems::ignoreItem(unused, theStream);
		}
	});
}

void mappers::ProvinceMapper::createMappings()
{
	for (const auto& mapping: mappings)
	{
		// fix deliberate errors where we leave mappings without keys (wastelands and lakes comes to mind):
		if (mapping.getV3Provinces().empty())
			continue;
		if (mapping.getEU5Locations().empty())
			continue;

		for (const auto& v3Name: mapping.getV3Provinces())
		{
			if (!v3Name.empty())
				V3ToEU5LocationMap.emplace(v3Name, mapping.getEU5Locations());
		}
		for (const auto& eu5Name: mapping.getEU5Locations())
		{
			if (!eu5Name.empty())
				EU5ToVic3ProvinceMap.emplace(eu5Name, mapping.getV3Provinces());
		}
	}
}

std::vector<std::string> mappers::ProvinceMapper::getEU5Locations(const std::string& v3Province) const
{
	if (const auto eu5Locations = getEU5LocationsPtr(v3Province); eu5Locations)
		return *eu5Locations;

	return {};
}

std::vector<std::string> mappers::ProvinceMapper::getV3Provinces(const std::string& eu5Location) const
{
	if (const auto v3Provinces = getV3ProvincesPtr(eu5Location); v3Provinces)
		return *v3Provinces;

	return {};
}

const std::vector<std::string>* mappers::ProvinceMapper::getEU5LocationsPtr(const std::string& v3Province) const
{
	if (const auto eu5Locations = V3ToEU5LocationMap.find(v3Province); eu5Locations != V3ToEU5LocationMap.end())
		return &eu5Locations->second;

	return nullptr;
}

const std::vector<std::string>* mappers::ProvinceMapper::getV3ProvincesPtr(const std::string& eu5Location) const
{
	if (const auto v3Provinces = EU5ToVic3ProvinceMap.find(eu5Location); v3Provinces != EU5ToVic3ProvinceMap.end())
		return &v3Provinces->second;

	return nullptr;
}
