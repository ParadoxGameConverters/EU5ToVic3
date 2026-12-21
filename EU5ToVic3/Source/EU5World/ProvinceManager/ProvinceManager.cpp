#include "ProvinceManager.h"
#include "BuildingManager/BuildingManager.h"
#include "CountryManager/CountryManager.h"
#include "CultureManager/CultureManager.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "Log.h"
#include "ProvinceManager/EU5PopManager.h"
#include "ReligionManager/ReligionManager.h"
#include <ranges>

void EU5::ProvinceManager::loadProvinces(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ProvinceManager::registerKeys()
{
	registerKeyword("locations", [this](const std::string& unused, std::istream& theStream) {
		parseStream(theStream); // locations={ locations={ 1={ ... } } }: the inner block holds the IDs, and the same keys read it.
	});
	registerRegex(commonItems::integerRegex, [this](const std::string& numberString, std::istream& theStream) {
		parseLocation(numberString, theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::ProvinceManager::parseLocation(const std::string& numberString, std::istream& theStream)
{
	// The metadata already registered every location under its ID: compatibility={ locations={ stockholm norrtalje ... } } made
	// stockholm 1 and norrtalje 2. So when the save gets here with 2={ owner=3 ... }, that block is norrtalje's data.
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
void EU5::ProvinceManager::linkCountries(const CountryManager& countryManager) const
{
	auto counter = 0;
	std::map<int, int> brokenOwners; // country ID, number of locations pointing at it.

	for (const auto& location: locations | std::views::values)
	{
		if (const auto& ownerID = location->getOwnerID(); ownerID)
		{
			if (const auto& owner = countryManager.getCountry(*ownerID); owner)
			{
				location->setOwnerTag(owner->getTag());
				++counter;
			}
			else
				++brokenOwners[*ownerID];
		}
		if (const auto& controllerID = location->getControllerID(); controllerID)
			if (const auto& controller = countryManager.getCountry(*controllerID); controller)
				location->setControllerTag(controller->getTag());
		for (const auto& coreID: location->getCoreIDs())
			if (const auto& coreOwner = countryManager.getCountry(coreID); coreOwner)
				location->addCore(coreOwner->getTag());
	}

	auto orphanedLocations = 0;
	for (const auto& [ownerID, locationCount]: brokenOwners)
	{
		Log(LogLevel::Debug) << "Country " << ownerID << " owns " << locationCount << " locations but doesn't exist. Those are unowned now.";
		orphanedLocations += locationCount;
	}
	if (!brokenOwners.empty())
		Log(LogLevel::Warning) << brokenOwners.size() << " countries that don't exist own " << orphanedLocations << " locations. Those are unowned now.";

	Log(LogLevel::Info) << "<> " << counter << " locations updated.";
}

void EU5::ProvinceManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	std::map<int, int> brokenCultures;

	for (const auto& location: locations | std::views::values)
	{
		if (!location->getCultureID())
			continue;
		if (const auto& cultureName = cultureManager.getCultureName(*location->getCultureID()); cultureName)
		{
			location->setCulture(*cultureName);
			++counter;
		}
		else
			++brokenCultures[*location->getCultureID()];
	}

	auto unculturedLocations = 0;
	for (const auto& [cultureID, locationCount]: brokenCultures)
	{
		Log(LogLevel::Debug) << "Culture " << cultureID << " is dominant in " << locationCount << " locations but has no definition.";
		unculturedLocations += locationCount;
	}
	if (!brokenCultures.empty())
		Log(LogLevel::Warning) << brokenCultures.size() << " cultures without a definition are dominant in " << unculturedLocations << " locations.";

	Log(LogLevel::Info) << "<> " << counter << " locations updated.";
}

void EU5::ProvinceManager::linkReligions(const ReligionManager& religionManager) const
{
	auto counter = 0;
	std::map<int, int> brokenReligions;

	for (const auto& location: locations | std::views::values)
	{
		if (!location->getReligionID())
			continue;
		if (const auto& religionName = religionManager.getReligionName(*location->getReligionID()); religionName)
		{
			location->setReligion(*religionName);
			++counter;
		}
		else
			++brokenReligions[*location->getReligionID()];
	}

	auto unbelievingLocations = 0;
	for (const auto& [religionID, locationCount]: brokenReligions)
	{
		Log(LogLevel::Debug) << "Religion " << religionID << " is dominant in " << locationCount << " locations but has no definition.";
		unbelievingLocations += locationCount;
	}
	if (!brokenReligions.empty())
		Log(LogLevel::Warning) << brokenReligions.size() << " religions without a definition are dominant in " << unbelievingLocations << " locations.";

	Log(LogLevel::Info) << "<> " << counter << " locations updated.";
}

void EU5::ProvinceManager::linkPops(const PopManager& popManager, const CountryManager& countryManager) const
{
	// Pops get filed with their locations. A pop that lost its culture or religion along the way (broken mod, deleted culture) takes
	// the location's, then the owner's, and failing all that, noculture and noreligion. A pop that doesn't exist doesn't get filed.
	auto counter = 0;
	auto missingPops = 0;
	auto culturesPatched = 0;
	auto religionsPatched = 0;

	for (const auto& location: locations | std::views::values)
	{
		std::shared_ptr<Country> owner;
		if (!location->getOwnerTag().empty())
			owner = countryManager.getCountry(location->getOwnerTag());

		for (const auto& popID: location->getPopIDs())
		{
			const auto& sourcePop = popManager.getPop(popID);
			if (!sourcePop)
			{
				if (!popManager.isEmptyPop(popID))
					++missingPops;
				continue;
			}
			auto pop = *sourcePop;

			if (patchPopCulture(pop, *location, owner))
				++culturesPatched;
			if (patchPopReligion(pop, *location, owner))
				++religionsPatched;

			location->addPop(pop);
			++counter;
		}
	}

	if (missingPops > 0)
		Log(LogLevel::Warning) << missingPops << " pops are referenced by locations but don't exist. Ignoring them.";
	if (culturesPatched > 0)
		Log(LogLevel::Warning) << culturesPatched << " pops had no usable culture and got their location's or owner's.";
	if (religionsPatched > 0)
		Log(LogLevel::Warning) << religionsPatched << " pops had no usable religion and got their location's or owner's.";
	Log(LogLevel::Info) << "<> " << counter << " pops filed with their locations.";
}

bool EU5::ProvinceManager::patchPopCulture(Pop& pop, const Location& location, const std::shared_ptr<Country>& owner)
{
	if (!pop.getCulture().empty())
		return false;
	if (!location.getCulture().empty())
		pop.setCulture(location.getCulture());
	else if (owner && !owner->getPrimaryCulture().empty())
		pop.setCulture(owner->getPrimaryCulture());
	else
		pop.setCulture("noculture");
	return true;
}

bool EU5::ProvinceManager::patchPopReligion(Pop& pop, const Location& location, const std::shared_ptr<Country>& owner)
{
	if (!pop.getReligion().empty())
		return false;
	if (!location.getReligion().empty())
		pop.setReligion(location.getReligion());
	else if (owner && !owner->getReligion().empty())
		pop.setReligion(owner->getReligion());
	else
		pop.setReligion("noreligion");
	return true;
}

void EU5::ProvinceManager::linkBuildings(const BuildingManager& buildingManager) const
{
	auto counter = 0;
	auto brokenCounter = 0;
	for (const auto& building: buildingManager.getBuildings() | std::views::values)
	{
		if (!building->getLocationID())
		{
			++brokenCounter;
			continue;
		}
		const auto& location = getSeenLocationByID(*building->getLocationID());
		if (!location)
		{
			++brokenCounter;
			continue;
		}
		location->addBuilding(building->getType(), building->getLevel());
		++counter;
	}
	if (brokenCounter > 0)
		Log(LogLevel::Warning) << brokenCounter << " buildings stand in locations that don't exist. Demolishing them.";
	Log(LogLevel::Info) << "<> " << counter << " buildings updated.";
}
