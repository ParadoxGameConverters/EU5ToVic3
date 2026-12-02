#include "ProvinceManager.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "Log.h"

void EU5::ProvinceManager::loadProvinces(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ProvinceManager::registerKeys()
{
	registerKeyword("locations", [this](const std::string& unused, std::istream& theStream) {
		parseStream(theStream); // Double-tapping locations keyword.
	});
	registerRegex(commonItems::integerRegex, [this](const std::string& numberString, std::istream& theStream) {
		// Step 1. Find what location we're talking about.
		int locationID = 0;
		try
		{
			locationID = std::stoi(numberString);
		}
		catch (const std::exception&)
		{
			Log(LogLevel::Warning) << "Location ID (" << numberString << ") is not a sane number. Ignoring.";
			commonItems::ignoreItem(numberString, theStream);
			return;
		}
		const auto theLocation = getSeenLocationByID(locationID);
		if (!theLocation)
		{
			Log(LogLevel::Warning) << "Attempting to load location data for (" << numberString << ") which is NOT registered. THIS IS CORRUPTION-LEVEL BAD.";
			commonItems::ignoreItem(numberString, theStream);
			return;
		}
		theLocation->parseData(theStream);
		locations.emplace(theLocation->getName(), theLocation);
		// There is no Step 2.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::ProvinceManager::registerLocation(int theLocationID, const std::string& locationName)
{
	if (seenLocationsByID.contains(theLocationID))
	{
		Log(LogLevel::Warning) << "Attempting to register location " << locationName << " (" << theLocationID << ") whose ID is already registered. Ignoring.";
		return;
	}
	if (seenLocations.contains(locationName))
	{
		Log(LogLevel::Warning) << "Attempting to register location " << locationName << " (" << theLocationID << ") which is already registered. Ignoring.";
		return;
	}

	auto newLocation = std::make_shared<Location>(theLocationID, locationName);
	seenLocations.emplace(locationName, newLocation);
	seenLocationsByID.emplace(theLocationID, newLocation);
}

void EU5::ProvinceManager::classifyLocations(const DefaultMapParser& defaultMapParser) const
{
	// Every location we've seen in the save gets its map flags. default.map knows them by name, the save knows them by ID, and the
	// two meet here.
	auto seas = 0;
	auto lakes = 0;
	auto impassables = 0;
	auto nonOwnables = 0;
	auto coastals = 0;

	for (const auto& [locationName, location]: seenLocations)
	{
		if (defaultMapParser.isSea(locationName))
		{
			location->setSea();
			++seas;
		}
		if (defaultMapParser.isLake(locationName))
		{
			location->setLake();
			++lakes;
		}
		if (defaultMapParser.isImpassable(locationName))
		{
			location->setImpassable();
			++impassables;
		}
		if (defaultMapParser.isNonOwnable(locationName))
		{
			location->setNonOwnable();
			++nonOwnables;
		}
		if (defaultMapParser.isCoastal(locationName))
		{
			location->setCoastal();
			++coastals;
		}
	}

	Log(LogLevel::Info) << "<> Classified " << seas << " seas, " << lakes << " lakes, " << impassables << " impassables, " << nonOwnables << " non-ownables and "
							  << coastals << " coastal locations.";
}

std::shared_ptr<EU5::Location> EU5::ProvinceManager::getSeenLocationByID(int theID) const
{
	if (const auto& locationItr = seenLocationsByID.find(theID); locationItr != seenLocationsByID.end())
		return locationItr->second;
	return nullptr;
}