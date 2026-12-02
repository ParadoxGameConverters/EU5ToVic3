#include "State.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "Province.h"

void V3::State::loadState(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	updateProvinces();
}

void V3::State::registerKeys()
{
	registerKeyword("subsistence_building", [this](std::istream& theStream) {
		subsistenceBuilding = commonItems::getString(theStream);
	});
	registerKeyword("provinces", [this](std::istream& theStream) {
		for (const auto& provinceName: commonItems::getStrings(theStream))
		{
			auto theProvinceName = provinceName;
			std::transform(theProvinceName.begin(), theProvinceName.end(), theProvinceName.begin(), ::toupper);
			if (theProvinceName.starts_with("X") && theProvinceName.size() == 7)
				theProvinceName = "x" + theProvinceName.substr(1, theProvinceName.length() - 1); // from "x12345a" to x12345A
			else
				Log(LogLevel::Warning) << "Loading province " << theProvinceName << " in unknown format!";
			const auto province = std::make_shared<Province>();
			province->setName(theProvinceName);
			provinces.emplace(theProvinceName, province);
		}
	});
	registerKeyword("prime_land", [this](std::istream& theStream) {
		for (const auto& provinceName: commonItems::getStrings(theStream))
		{
			auto theProvinceName = provinceName;
			std::transform(theProvinceName.begin(), theProvinceName.end(), theProvinceName.begin(), ::toupper);
			if (theProvinceName.starts_with("X") && theProvinceName.size() == 7)
				theProvinceName = "x" + theProvinceName.substr(1, theProvinceName.length() - 1);
			else
				Log(LogLevel::Warning) << "Encountered prime province " << theProvinceName << " in unknown format!";
			primeProvinces.emplace(theProvinceName);
		}
	});
	registerKeyword("impassable", [this](std::istream& theStream) {
		for (const auto& provinceName: commonItems::getStrings(theStream))
		{
			auto theProvinceName = provinceName;
			std::transform(theProvinceName.begin(), theProvinceName.end(), theProvinceName.begin(), ::toupper);
			if (theProvinceName.starts_with("X") && theProvinceName.size() == 7)
				theProvinceName = "x" + theProvinceName.substr(1, theProvinceName.length() - 1);
			else
				Log(LogLevel::Warning) << "Encountered impassable province " << theProvinceName << " in unknown format!";
			impassableProvinces.emplace(theProvinceName);
		}
	});
	registerKeyword("traits", [this](std::istream& theStream) {
		traits = commonItems::getStrings(theStream);
	});
	registerKeyword("arable_land", [this](std::istream& theStream) {
		cappedResources["bg_agriculture"] = commonItems::getInt(theStream);
	});
	registerKeyword("arable_resources", [this](std::istream& theStream) {
		arableResources = commonItems::getStrings(theStream);
	});
	registerKeyword("capped_resources", [this](std::istream& theStream) {
		for (const auto& [resource, amount]: commonItems::assignments(theStream).getAssignments())
		{
			try
			{
				cappedResources[resource] = std::stoi(amount);
			}
			catch (const std::exception& e)
			{
				Log(LogLevel::Error) << "Failed reading amount of " << resource << " in the state: " << e.what();
			}
		}
	});
	registerKeyword("id", [this](std::istream& theStream) {
		ID = commonItems::getInt(theStream);
	});
	registerKeyword("naval_exit_id", [this](std::istream& theStream) {
		navalExitID = commonItems::getInt(theStream);
		coastal = true;
	});
	registerKeyword("port", [this](std::istream& theStream) {
		auto theProvinceName = commonItems::getString(theStream);
		std::transform(theProvinceName.begin(), theProvinceName.end(), theProvinceName.begin(), ::toupper);
		if (theProvinceName.starts_with("X") && theProvinceName.size() == 7)
			theProvinceName = "x" + theProvinceName.substr(1, theProvinceName.length() - 1);
		else
			Log(LogLevel::Warning) << "Encountered port " << theProvinceName << " in unknown format!";
		if (provinces.contains(theProvinceName))
			provinces.at(theProvinceName)->setPort();
		else
			Log(LogLevel::Warning) << "Port province " << theProvinceName << " isn't defined in the state! (Vanilla?) Map error. Ignoring port.";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void V3::State::updateProvinces() const
{
	for (const auto& impassableProvince: impassableProvinces)
	{
		if (provinces.contains(impassableProvince))
			provinces.at(impassableProvince)->setImpassable();
		else
			Log(LogLevel::Warning) << "Impassable province " << impassableProvince << " isn't defined in the state " << name << "! Ignoring.";
	}
	for (const auto& primeProvince: primeProvinces)
	{
		if (provinces.contains(primeProvince))
			provinces.at(primeProvince)->setPrime();
		else
			Log(LogLevel::Warning) << "Prime province " << primeProvince << " isn't defined in the state " << name << "! Ignoring.";
	}
}

std::shared_ptr<V3::Province> V3::State::getProvince(const std::string& provinceName) const
{
	if (provinces.contains(provinceName))
		return provinces.at(provinceName);
	return nullptr;
}

bool V3::State::isSea() const
{
	// We allow for a sea to be mismapped along regular provinces as vanilla has a few seas so mismapped (CHAD! KORDOFAN! Literally everywhere!).

	return std::all_of(provinces.begin(), provinces.end(), [](const std::pair<std::string, std::shared_ptr<Province>>& province) {
		return province.second->isSea();
	});
}

bool V3::State::isLake() const
{
	// We allow for a lakes to be mismapped along regular provinces as vanilla has a few lakes so mismapped.

	return std::all_of(provinces.begin(), provinces.end(), [](const std::pair<std::string, std::shared_ptr<Province>>& province) {
		return province.second->isLake();
	});
}
