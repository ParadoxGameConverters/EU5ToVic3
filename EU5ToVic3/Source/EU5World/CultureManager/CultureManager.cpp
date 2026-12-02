#include "CultureManager.h"
#include "CommonRegexes.h"
#include "CultureLoader/CultureLoader.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void EU5::CultureManager::loadCultures(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::CultureManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& cultureID, std::istream& theStream) {
		// Deleted entries are left behind as 123=none. Those we skip.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto cultureStream = std::stringstream(suspiciousItem);
		const auto newCulture = std::make_shared<SaveCulture>(cultureStream, std::stoi(cultureID));
		if (newCulture->getName().empty())
		{
			Log(LogLevel::Warning) << "Culture " << cultureID << " has neither name nor definition. Dropping it.";
			return;
		}
		cultures.emplace(newCulture->getID(), newCulture);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::CultureManager::flagDynamicCultures(const CultureLoader& cultureLoader) const
{
	auto counter = 0;
	for (const auto& culture: cultures | std::views::values)
		if (!cultureLoader.containsCulture(culture->getName()))
		{
			culture->setDynamic();
			++counter;
		}
	Log(LogLevel::Info) << "<> " << counter << " cultures are unknown to the installation and will need generating.";
}

std::shared_ptr<EU5::SaveCulture> EU5::CultureManager::getCulture(const int theID) const
{
	if (const auto& cultureItr = cultures.find(theID); cultureItr != cultures.end())
		return cultureItr->second;
	return nullptr;
}

std::optional<std::string> EU5::CultureManager::getCultureName(const int theID) const
{
	if (const auto& culture = getCulture(theID); culture)
		return culture->getName();
	return std::nullopt;
}

std::vector<std::shared_ptr<EU5::SaveCulture>> EU5::CultureManager::getDynamicCultures() const
{
	std::vector<std::shared_ptr<SaveCulture>> dynamicCultures;
	for (const auto& culture: cultures | std::views::values)
		if (culture->isDynamic())
			dynamicCultures.emplace_back(culture);
	return dynamicCultures;
}
