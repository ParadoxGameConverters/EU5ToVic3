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
		const auto newCulture = std::make_shared<SaveCulture>(theStream, std::stoi(cultureID));
		if (newCulture->foundScalar())
			return;
		if (newCulture->getName().empty())
		{
			Log(LogLevel::Warning) << "Culture " << cultureID << " has neither name nor definition. Dropping it.";
			return;
		}
		cultures.emplace(newCulture->getID(), newCulture);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::CultureManager::flagCulturesFromMissingMods(const CultureLoader& cultureLoader) const
{
	// A merged culture is named after the group it merged (italian_group) and stems from one of its members (acciaioli_bank_culture),
	// so we know its definition. One from a missing mod stems from nothing we know, by name or by definition.
	auto counter = 0;
	for (const auto& culture: cultures | std::views::values)
		if (!cultureLoader.containsCulture(culture->getName()) && !cultureLoader.containsCulture(culture->getDefinition()))
		{
			culture->setFromMissingMod();
			Log(LogLevel::Debug) << "Culture " << culture->getName() << " (" << culture->getDefinition() << ") comes from a mod that is missing.";
			++counter;
		}
	if (counter > 0)
		Log(LogLevel::Warning) << counter << " cultures come from mods that are missing.";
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
