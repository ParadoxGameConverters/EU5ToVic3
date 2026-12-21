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

	loadPortsFile(modFS);
	loadCrossingsFile(modFS);

	Log(LogLevel::Info) << "<> " << seas.size() << " seas, " << lakes.size() << " lakes, " << impassables.size() << " impassables, " << nonOwnables.size()
							  << " non-ownables, " << ports.size() << " ports and " << crossings.size() << " locations with sea crossings registered.";
}

void EU5::DefaultMapParser::loadPortsFile(const commonItems::ModFilesystem& modFS)
{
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
}

void EU5::DefaultMapParser::loadCrossingsFile(const commonItems::ModFilesystem& modFS)
{
	if (const auto& adjacenciesFile = modFS.GetActualFileLocation("in_game/map_data/" + adjacenciesFileName); adjacenciesFile)
	{
		std::ifstream adjacenciesStream(*adjacenciesFile);
		if (adjacenciesStream.is_open())
			loadCrossings(adjacenciesStream);
		else
			Log(LogLevel::Warning) << "Could not open " << adjacenciesFile->string() << ". Colonies won't spread across straits.";
		adjacenciesStream.close();
	}
	else
	{
		Log(LogLevel::Warning) << "There is no in_game/map_data/" << adjacenciesFileName << ". Colonies won't spread across straits.";
	}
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
		readMapFileName(theStream, portsFileName);
	});
	registerKeyword("adjacencies", [this](std::istream& theStream) {
		readMapFileName(theStream, adjacenciesFileName);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::DefaultMapParser::readMapFileName(std::istream& theStream, std::string& fileName)
{
	// The other map files sit next to default.map, so a name with a path in it leads somewhere we don't want to go.
	const auto& newFileName = commonItems::getString(theStream);
	if (newFileName.empty() || newFileName.find_first_of("/\\") != std::string::npos)
		Log(LogLevel::Warning) << "default.map points to a weird map file (" << newFileName << "). Sticking with " << fileName << ".";
	else
		fileName = newFileName;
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

void EU5::DefaultMapParser::loadCrossings(std::istream& theStream)
{
	// From;To;Type;Through;start_x;start_y;stop_x;stop_y;Comment
	// messina;reggiocal;sea;strait_messina;8396;5518;8404;5519;xxx
	// bardawil_coast;gulf_suez;canal;suez;9168;5106;9173;5029;Suez Canal - TBD pixel coords from map team
	// A sea crossing joins two land locations across the water. The canals join two seas through the land, so no country walks them.
	// Through, the sea crossed, is left alone: in 1.4 it isn't always next to both ends (kaseg is on zadar_strait, not kvarner_gulf), and
	// we only need to know who reaches whom.
	commonItems::absorbBOM(theStream);
	std::string line;
	while (std::getline(theStream, line))
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (line.empty() || line.starts_with('#') || line.starts_with("From;"))
			continue;

		std::stringstream lineStream(line);
		std::string from;
		std::string to;
		std::string type;
		std::getline(lineStream, from, ';');
		std::getline(lineStream, to, ';');
		std::getline(lineStream, type, ';');
		if (from.empty() || to.empty() || type.empty() || (from + to).find_first_of(" \t") != std::string::npos)
		{
			Log(LogLevel::Warning) << "Broken line in adjacencies file: " << line;
			continue;
		}
		if (type != "sea")
			continue;
		crossings[from].emplace(to);
		crossings[to].emplace(from);
	}
}
