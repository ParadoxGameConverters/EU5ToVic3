#include "EU5PopManager.h"
#include "CommonRegexes.h"
#include "CultureManager/CultureManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionManager/ReligionManager.h"
#include <cmath>
#include <ranges>

void EU5::PopManager::loadPops(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::PopManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	// "needed" holds pop demands, and we don't care.
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& popID, std::istream& theStream) {
		// Dead pops linger as 123=none.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto popStream = std::stringstream(suspiciousItem);
		pops.emplace(std::stoll(popID), std::make_shared<Pop>(popStream));
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::PopManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	std::map<int, int> brokenCultures; // culture ID, number of pops pointing at it.

	for (const auto& pop: pops | std::views::values)
	{
		if (!pop->getCultureID())
			continue; // Either we already have a name, or there's nothing to link. Location will sort it out.
		if (const auto& cultureName = cultureManager.getCultureName(*pop->getCultureID()); cultureName)
		{
			pop->setCulture(*cultureName);
			++counter;
		}
		else
			++brokenCultures[*pop->getCultureID()];
	}

	// One line per broken culture. A broken culture can easily be shared by thousands of pops and we don't need thousands of lines.
	for (const auto& [cultureID, popCount]: brokenCultures)
		Log(LogLevel::Warning) << "Culture " << cultureID << " is referenced by " << popCount
									  << " pops but has no definition! They'll get their location's culture instead.";

	Log(LogLevel::Info) << "<> " << counter << " pops updated.";
}

void EU5::PopManager::linkReligions(const ReligionManager& religionManager) const
{
	auto counter = 0;
	std::map<int, int> brokenReligions;

	for (const auto& pop: pops | std::views::values)
	{
		if (!pop->getReligionID())
			continue;
		if (const auto& religionName = religionManager.getReligionName(*pop->getReligionID()); religionName)
		{
			pop->setReligion(*religionName);
			++counter;
		}
		else
			++brokenReligions[*pop->getReligionID()];
	}

	for (const auto& [religionID, popCount]: brokenReligions)
		Log(LogLevel::Warning) << "Religion " << religionID << " is referenced by " << popCount
									  << " pops but has no definition! They'll get their location's religion instead.";

	Log(LogLevel::Info) << "<> " << counter << " pops updated.";
}

std::shared_ptr<EU5::Pop> EU5::PopManager::getPop(const long long theID) const
{
	if (const auto& popItr = pops.find(theID); popItr != pops.end())
		return popItr->second;
	return nullptr;
}

double EU5::PopManager::getTotalSize() const
{
	auto total = 0.0;
	for (const auto& pop: pops | std::views::values)
		if (std::isfinite(pop->getSize()) && pop->getSize() > 0)
			total += pop->getSize();
	return total;
}
