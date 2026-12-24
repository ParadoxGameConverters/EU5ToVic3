#include "LocalizationManager.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "PoliticalManager/Country/Country.h"
#include "Vic3Languages.h"
#include <ranges>

namespace
{
bool isKnown(const V3::LocalizationLoader& knownLocs, const std::string& key, const std::string& language)
{
	// Known in *this* language. Decentralized World names its nations everywhere, but has adjectives in english only.
	const auto& locMap = knownLocs.getLocMapForKey(key);
	return locMap && locMap->contains(language);
}

// The name of a religion or a culture, in every language the game doesn't have it in.
void localizeDefinition(V3::LocalizationManager::Locs& locs,
	 const std::string& name,
	 const std::map<std::string, std::string>& locBlock,
	 const bool inGameAlready,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& language: helpers::vic3Languages)
	{
		if (isKnown(knownLocs, name, language))
			continue;
		// Our own loc in this language, our own in english, or what the game already says in english.
		if (locBlock.contains(language))
			locs[language].emplace(name, locBlock.at(language));
		else if (locBlock.contains("english"))
			locs[language].emplace(name, locBlock.at("english"));
		else if (const auto& loc = knownLocs.getLocForKey(name, language); loc)
			locs[language].emplace(name, *loc);
		else if (!inGameAlready)
			locs[language].emplace(name, name); // Better an ugly name than a missing one.
	}
}
} // namespace

void V3::LocalizationManager::localizeCountries(const std::map<std::string, std::shared_ptr<Country>>& countries, const LocalizationLoader& knownLocs)
{
	for (const auto& country: countries | std::views::values)
	{
		const auto& tag = country->getTag();
		// A vanilla tag goes by its vanilla name, even when an EU5 country took it over. Only tags Vic3 has no names for get ours,
		// and so do countries that went by a name of their own in EU5 (the Yuan ruling China stay the Yuan).
		const auto ownName = country->getSourceCountry() && country->getSourceCountry()->hasCustomName();
		for (const auto& language: helpers::vic3Languages)
		{
			auto& locs = countryLocs[language];
			if (ownName || !isKnown(knownLocs, tag, language))
				locs.emplace(tag, country->getName(language));
			if (ownName || !isKnown(knownLocs, tag + "_ADJ", language))
				locs.emplace(tag + "_ADJ", country->getAdjective(language));
			// Always overwrite flavor to avoid anachronistic loc.
			locs.emplace(tag + "_FLAVOR_TEXT", "$GENERIC_FLAVOR_TEXT$");
		}
	}
}

void V3::LocalizationManager::localizeReligions(const std::map<std::string, mappers::ReligionDef>& religions, const LocalizationLoader& knownLocs)
{
	for (const auto& religion: religions | std::views::values)
		localizeDefinition(religionLocs, religion.name, religion.locBlock, religion.skipExport, knownLocs);
}

void V3::LocalizationManager::localizeCultures(const std::map<std::string, mappers::CultureDef>& cultures, const LocalizationLoader& knownLocs)
{
	for (const auto& culture: cultures | std::views::values)
	{
		localizeDefinition(cultureLocs, culture.name, culture.locBlock, culture.skipExport, knownLocs);

		// Generated cultures carry name lists EU5 names for. Those are english only, since we read them off disk.
		for (const auto& [name, locName]: culture.nameLocBlock)
			if (!knownLocs.getLocMapForKey(name))
				for (const auto& language: helpers::vic3Languages)
					cultureNameLocs[language].emplace(name, locName);
	}
}

void V3::LocalizationManager::localizeCharacters(const std::map<std::string, std::shared_ptr<Country>>& countries, const LocalizationLoader& knownLocs)
{
	for (const auto& country: countries | std::views::values)
		for (const auto& character: country->getProcessedData().characters)
			for (const auto& [key, texts]: character.localizations)
			{
				if (knownLocs.getLocMapForKey(key))
					continue;
				// Our language, or english should EU5 have no text in ours.
				for (const auto& language: helpers::vic3Languages)
					if (texts.contains(language))
						characterLocs[language].emplace(key, texts.at(language));
					else if (texts.contains("english"))
						characterLocs[language].emplace(key, texts.at("english"));
			}
}
