#include "PoliticalManager.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "Country/Country.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/CountryDefinitionLoader/CountryDefinitionLoader.h"
#include "Log.h"
#include "Mappers/CountryMapper/CountryMapper.h"
#include "PoliticalManager/TechValues/TechValues.h"
#include "PopManager/PopManager.h"
#include <algorithm>
#include <numeric>
#include <ranges>

void V3::PoliticalManager::initializeVanillaCountries(const commonItems::ModFilesystem& modFS, const commonItems::ModFilesystem& vanillaFS)
{
	Log(LogLevel::Info) << "-> Loading Vanilla Countries.";
	CountryDefinitionLoader definitionLoader;
	definitionLoader.loadCommonCountries(modFS);
	definitionLoader.reloadCommonCountries(vanillaFS);
	countries = definitionLoader.getCountries();
	dynamicTags = definitionLoader.getDynamicTags();
	Log(LogLevel::Info) << "<> " << countries.size() << " vanilla countries loaded.";

	Log(LogLevel::Info) << "-> Loading Vanilla Country Histories.";
	vanillaCountryHistoryLoader.loadVanillaCountryHistories(modFS);
	for (const auto& [tag, historyElements]: vanillaCountryHistoryLoader.getCountryHistoryElements())
		if (countries.contains(tag))
			countries.at(tag)->setVanillaHistoryElements(historyElements);
	Log(LogLevel::Info) << "<> " << vanillaCountryHistoryLoader.getCountryHistoryElements().size() << " vanilla country histories loaded.";

	Log(LogLevel::Info) << "-> Loading Vanilla Population Histories.";
	vanillaPopulationHistoryLoader.loadVanillaPopulationHistories(modFS);
	for (const auto& [tag, historyElements]: vanillaPopulationHistoryLoader.getPopulationHistoryElements())
		if (countries.contains(tag))
			countries.at(tag)->setVanillaPopulationElements(historyElements);
	Log(LogLevel::Info) << "<> " << vanillaPopulationHistoryLoader.getPopulationHistoryElements().size() << " vanilla population histories loaded.";

	Log(LogLevel::Info) << "-> Loading Vanilla Characters.";
	vanillaCharacterLoader.loadVanillaCharacters(modFS);
	for (const auto& [tag, historyElements]: vanillaCharacterLoader.getCharacterElements())
		if (countries.contains(tag))
			countries.at(tag)->setVanillaCharacterElements(historyElements);
	Log(LogLevel::Info) << "<> " << vanillaCharacterLoader.getCharacterElements().size() << " vanilla characters loaded.";

	Log(LogLevel::Info) << "-> Loading Vanilla Diplomacy.";
	vanillaDiplomacyLoader.loadVanillaDiplomacy(modFS);
	Log(LogLevel::Info) << "<> Loaded " << vanillaDiplomacyLoader.getAgreementEntries().size() << " vanilla agreements, "
							  << vanillaDiplomacyLoader.getRelationEntries().size() << " vanilla relations and " << vanillaDiplomacyLoader.getTruceEntries().size()
							  << " vanilla truces.";

	Log(LogLevel::Info) << "-> Loading Vanilla Diplomatic Plays.";
	vanillaDiplomaticPlayLoader.loadVanillaDiplomaticPlays(modFS);
	for (const auto& [tag, historyElements]: vanillaDiplomaticPlayLoader.getDiploPlayElements())
		if (countries.contains(tag))
			countries.at(tag)->setVanillaDiplomaticPlayElements(historyElements);
	Log(LogLevel::Info) << "<> " << vanillaDiplomaticPlayLoader.getDiploPlayElements().size() << " vanilla diplomatic plays loaded.";
}

void V3::PoliticalManager::loadCountryTierMapperRules(const std::filesystem::path& filePath)
{
	countryTierMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadPopulationSetupMapperRules(const std::filesystem::path& filePath)
{
	populationSetupMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadIdeaEffectMapperRules(const std::filesystem::path& filePath)
{
	ideaEffectMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadTechSetupMapperRules(const std::filesystem::path& filePath)
{
	techSetupMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadCountryMapper(const std::shared_ptr<mappers::CountryMapper>& theCountryMapper)
{
	countryMapper = theCountryMapper;
	for (const auto& countryTag: countries | std::views::keys)
	{
		countryMapper->registerKnownVanillaV3Tag(countryTag);
		// Decentralized World tags fill land nobody converted. An EU5 country walking in on one would inherit DW's clay and pops.
		if (isTagDWOnly(countryTag))
			countryMapper->registerReservedV3Tag(countryTag);
	}
	for (const auto& dynamicTag: dynamicTags)
		countryMapper->registerReservedV3Tag(dynamicTag);
}

void V3::PoliticalManager::importEU5Countries(const std::map<std::string, std::shared_ptr<EU5::Country>>& eu5Countries)
{
	Log(LogLevel::Info) << "-> Moving over EU5 Countries.";

	if (!countryMapper)
	{
		Log(LogLevel::Error) << "Importing EU5 countries without a country mapper? Not importing anything!";
		return;
	}

	for (const auto& [eu5Tag, eu5country]: eu5Countries)
	{
		if (!eu5country)
		{
			Log(LogLevel::Warning) << "EU5 country " << eu5Tag << " is not initialized. Not importing.";
			continue;
		}

		auto v3Tag = countryMapper->assignV3TagToEU5Country(eu5country);

		std::shared_ptr<Country> country;
		if (countries.contains(v3Tag))
		{
			country = countries.at(v3Tag);
		}
		else
		{
			country = std::make_shared<Country>();
			country->setTag(v3Tag);
			countries.emplace(v3Tag, country);
		}

		country->setSourceCountry(eu5country);
	}

	Log(LogLevel::Info) << "<> Vic3 now has " << countries.size() << " known countries.";
}

void V3::PoliticalManager::generateDecentralizedCountries(const ClayManager& clayManager, const PopManager& popManager)
{
	Log(LogLevel::Info) << "-> Generating decentralized countries.";

	// How do we generate decentralized states? We look at states and their unowned substates.
	// Those substates with a particular culture are banded together and shoved into a new country.
	// If there's no demographic available (mapping from a wasteland or out of scope), we load
	// cultural information (not demographics!) from vanilla sources.

	if (!countryMapper)
	{
		Log(LogLevel::Error) << "Generating decentralized countries without a country mapper? Can't hand out tags!";
		return;
	}

	auto sortedSubstates = sortSubStatesByCultures(clayManager, popManager);

	for (const auto& [culture, subStates]: sortedSubstates)
	{
		generateDecentralizedCountry(culture, subStates);
	}

	Log(LogLevel::Info) << "<> Generated " << sortedSubstates.size() << " decentralized countries.";
}

void V3::PoliticalManager::generateDecentralizedCountry(const std::string& culture, const std::vector<std::shared_ptr<SubState>>& subStates)
{
	auto v3tag = countryMapper->requestNewV3Tag();
	auto newCountry = std::make_shared<Country>();
	newCountry->setTag(v3tag);
	newCountry->setSubStates(subStates);
	ProcessedData data;
	data.cultures.emplace(culture);
	data.type = "decentralized";
	newCountry->setProcessedData(data);
	for (const auto& subState: newCountry->getSubStates())
		subState->setOwner(newCountry);

	countries.emplace(v3tag, newCountry);
	// ... fingers crossed?
}

V3::PoliticalManager::CulturalSubStates V3::PoliticalManager::sortSubStatesByCultures(const ClayManager& clayManager, const PopManager& popManager)
{
	CulturalSubStates culturalSubStates;

	for (const auto& [stateName, state]: clayManager.getStates())
	{
		for (const auto& subState: state->getSubStates())
		{
			if (subState->getOwner()) // don't need owned substates.
				continue;

			// Does this substate have a leading demographic? Or any demographic?
			std::string leadCulture;
			if (!subState->getDemographics().empty())
			{
				leadCulture = getDominantDemographic(subState->getDemographics());
			}
			else
			{
				// Ask popmanager for something vanillaish for the entire state (can't use our substates for this).
				leadCulture = popManager.getDominantDWCulture(stateName);
			}
			if (!culturalSubStates.contains(leadCulture))
				culturalSubStates.emplace(leadCulture, std::vector<std::shared_ptr<SubState>>{});
			culturalSubStates.at(leadCulture).push_back(subState);
		}
	}

	return culturalSubStates;
}

std::string V3::PoliticalManager::getDominantDemographic(const std::vector<Demographic>& demographics)
{
	std::map<std::string, double> cultureScores;

	for (const auto& demo: demographics)
	{
		if (cultureScores.contains(demo.culture))
			cultureScores.at(demo.culture) += demo.lowerRatio; // using lower ratio to represent farmers - the majority.
		else
			cultureScores.emplace(demo.culture, demo.lowerRatio);
	}

	const auto highest = std::max_element(std::begin(cultureScores), std::end(cultureScores), [](const auto& p1, const auto& p2) {
		return p1.second < p2.second;
	});

	return highest->first;
}

void V3::PoliticalManager::convertAllCountries(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const LocalizationLoader& v3LocLoader) const
{
	Log(LogLevel::Info) << "-> Converting countries.";
	auto decentralizedCounter = 0;
	auto vanillaCounter = 0;
	auto eu5Counter = 0;

	for (const auto& [tag, country]: countries)
	{
		// this is a freshly-generated decentralized country with no source data whatsoever.
		if (!country->getVanillaData() && !country->getSourceCountry() && country->getProcessedData().type == "decentralized")
		{
			country->generateDecentralizedData(v3LocLoader);
			++decentralizedCounter;
		}

		// this is a vic3-only (vanilla) country with no EU5 match. It's likely extinct.
		else if (country->getVanillaData() && !country->getSourceCountry())
		{
			country->copyVanillaData(v3LocLoader);
			++vanillaCounter;
		}

		// otherwise, this is a regular imported EU5 country
		else if (country->getSourceCountry())
		{
			country->convertFromEU5Country(clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader, ideaEffectMapper, countryTierMapper);
			++eu5Counter;
		}

		else
			Log(LogLevel::Warning) << "Country " << tag << " has no known sources! Not importing!";
	}

	Log(LogLevel::Info) << "<> Converted " << eu5Counter << " EU5 countries, " << vanillaCounter << " vanilla-only countries and " << decentralizedCounter
							  << " generated decentralized countries.";
}

void V3::PoliticalManager::determineAndApplyWesternization(const mappers::CultureMapper& cultureMapper, const Configuration::EUROCENTRISM eurocentrism)
{
	Log(LogLevel::Info) << "-> Determining Westernization.";
	double topTech = 0;
	double topInstitutions = 0;

	// Determine top tech/institutions.
	for (const auto& country: countries | std::views::values)
	{
		if (!country->getSourceCountry())
			continue; // we need only eu5 imports
		const auto& sourceCountry = country->getSourceCountry();
		if (sourceCountry->getLocations().empty())
			continue; // dead nations are stuck.
		const auto totalTechs = country->getTotalTechs();
		if (totalTechs > topTech)
			topTech = totalTechs;
		const auto currInstitutions = static_cast<double>(sourceCountry->getInstitutions().size());
		if (currInstitutions > topInstitutions)
			topInstitutions = currInstitutions;
	}

	// and distribute tech level.
	int civs = 0;
	int uncivs = 0;
	for (const auto& country: countries | std::views::values)
	{
		country->determineWesternizationWealthAndLiteracy(topTech, topInstitutions, cultureMapper, eurocentrism, populationSetupMapper);

		// Bookkeeping.
		if (!country->getSubStates().empty() && country->getSourceCountry())
		{
			if (country->getProcessedData().westernized)
				++civs;
			else
				++uncivs;
		}
	}
	Log(LogLevel::Info) << "<> There are " << civs << " westernized and " << uncivs << " unwesternized landed nations.";
}

void V3::PoliticalManager::setupTech()
{
	Log(LogLevel::Info) << "-> Setting up tech for landed EU5 countries.";

	/* EU4ToVic3 handed out techs purely by rank: the world's best got everything tech_setup.txt has, whatever the year. That gave
	 * early conversions railways and factories nobody could staff or pay for. EU5 knows how far along a country really is - the age
	 * it's researching in - so a country's percentile is scaled down by that: a country deep into the age of revolutions keeps its full
	 * percentile, one still in the age of traditions gets a sixth of it. The world leader of 1337 starts like vanilla's tier 6 laggards.
	 */
	const TechValues techValues(countries);
	auto counter = 0;
	for (const auto& [tag, country]: countries)
	{
		if (!TechValues::isValidCountryForTechConversion(*country))
			continue;

		const auto ageFactor = std::clamp(static_cast<double>(country->getSourceCountry()->getAge()) / EU5_AGES, 0.0, 1.0);
		const auto productionScore = techValues.getProductionTechPercentile(tag) * ageFactor;
		const auto militaryScore = techValues.getMilitaryTechPercentile(tag) * ageFactor;
		const auto societyScore = techValues.getSocietyTechPercentile(tag) * ageFactor;
		country->setTechs(techSetupMapper, productionScore, militaryScore, societyScore);
		++counter;
	}

	Log(LogLevel::Info) << "<> " << counter << " countries initialized.";
}

bool V3::PoliticalManager::isTagDecentralized(const std::string& v3Tag) const
{
	if (!countries.contains(v3Tag))
		return false;
	const auto& country = countries.at(v3Tag);

	// this means it's loaded from disk, and it's decentralized.
	if (country->getVanillaData() && (*country->getVanillaData()).type == "decentralized")
		return true;
	return false;
}

bool V3::PoliticalManager::isTagVanillaDecentralized(const std::string& v3Tag) const
{
	if (!countries.contains(v3Tag))
		return false;
	const auto& vanillaData = countries.at(v3Tag)->getVanillaData();
	return vanillaData && vanillaData->vanillaType == "decentralized";
}

bool V3::PoliticalManager::isTagDWOnly(const std::string& v3Tag) const
{
	if (!countries.contains(v3Tag))
		return false;
	// vanillaType comes from vanilla's own definitions. Loaded but untouched by vanilla means Decentralized World made it up.
	const auto& vanillaData = countries.at(v3Tag)->getVanillaData();
	return vanillaData && vanillaData->vanillaType.empty();
}

std::shared_ptr<V3::Country> V3::PoliticalManager::getCountry(const std::string& v3Tag) const
{
	if (countries.contains(v3Tag))
		return countries.at(v3Tag);
	return nullptr;
}

int V3::PoliticalManager::getWorldPopCount() const
{
	auto theCountries = std::views::values(countries);
	return getCountriesPopCount({theCountries.begin(), theCountries.end()});
}

int V3::PoliticalManager::getCountriesPopCount(std::vector<std::shared_ptr<Country>> theCountries)
{
	return std::accumulate(theCountries.begin(), theCountries.end(), 0, [](int sum, const auto& country) {
		return sum + country->getPopCount();
	});
}
