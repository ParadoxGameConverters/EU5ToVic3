#include "DefaultMapParser.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <fstream>
#include <sstream>

void EU5::DefaultMapParser::loadDefaultMap(const commonItems::ModFilesystem& modFS)
{
	// Mods with their own map replace default.map whole, so we take whatever modFS says is the one.
	const auto& file = modFS.GetActualFileLocation("in_game/map_data/default.map");
	if (!file)
		throw std::runtime_error("There is no in_game/map_data/default.map! We can't tell land from water without it.");

	registerKeys();
	parseFile(*file);
	clearRegisteredKeywords();

	if (const auto& portsFile = modFS.GetActualFileLocation("in_game/map_data/" + portsFileName); portsFile)
	{
		std::ifstream portsStream(*portsFile);
		if (portsStream.is_open())
			loadPorts(portsStream);
		else
			Log(LogLevel::Warning) << "Could not open " << portsFile->string() << ". Nothing will be coastal.";
		portsStream.close();
	}
	else
	{
		Log(LogLevel::Warning) << "There is no in_game/map_data/" << portsFileName << ". Nothing will be coastal.";
	}

	Log(LogLevel::Info) << "<> " << seas.size() << " seas, " << lakes.size() << " lakes, " << impassables.size() << " impassables, " << nonOwnables.size()
							  << " non-ownables and " << ports.size() << " ports registered.";
}

void EU5::DefaultMapParser::loadDefaultMap(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::DefaultMapParser::registerKeys()
{
	registerKeyword("sea_zones", [this](std::istream& theStream) {
		const auto& seaList = commonItems::getStrings(theStream);
		seas.insert(seaList.begin(), seaList.end());
	});
	registerKeyword("lakes", [this](std::istream& theStream) {
		const auto& lakeList = commonItems::getStrings(theStream);
		lakes.insert(lakeList.begin(), lakeList.end());
	});
	registerKeyword("impassable_mountains", [this](std::istream& theStream) {
		const auto& impassableList = commonItems::getStrings(theStream);
		impassables.insert(impassableList.begin(), impassableList.end());
	});
	registerKeyword("non_ownable", [this](std::istream& theStream) {
		const auto& nonOwnableList = commonItems::getStrings(theStream);
		nonOwnables.insert(nonOwnableList.begin(), nonOwnableList.end());
	});
	registerKeyword("ports", [this](std::istream& theStream) {
		const auto& fileName = commonItems::getString(theStream);
		if (fileName.empty() || fileName.find_first_of("/\\") != std::string::npos)
			Log(LogLevel::Warning) << "default.map points to a weird ports file (" << fileName << "). Sticking with " << portsFileName << ".";
		else
			portsFileName = fileName;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::DefaultMapParser::loadPorts(std::istream& theStream)
{
	// LandProvince;SeaZone;x;y;
	// stockholm;stockholms_skargard;8532;6945;x
	commonItems::absorbBOM(theStream); // Otherwise the header line is not recognized, and is taken for a port.
	std::string line;
	while (std::getline(theStream, line))
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (line.empty() || line.starts_with('#') || line.starts_with("LandProvince"))
			continue;

		std::stringstream lineStream(line);
		std::string landLocation;
		std::string seaZone;
		std::getline(lineStream, landLocation, ';');
		std::getline(lineStream, seaZone, ';');
		if (landLocation.empty() || seaZone.empty() || landLocation.find_first_of(" \t\r") != std::string::npos)
		{
			Log(LogLevel::Warning) << "Broken line in ports file: " << line;
			continue;
		}
		ports[landLocation].emplace(seaZone);
	}
}
