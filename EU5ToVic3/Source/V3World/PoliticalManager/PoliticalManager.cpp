#include "PoliticalManager.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "Country/Country.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/CountryDefinitionLoader/CountryDefinitionLoader.h"
#include "Loaders/LawLoader/LawLoader.h"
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

void V3::PoliticalManager::loadLawMapperRules(const std::filesystem::path& filePath)
{
	lawMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadLawDefinitions(const commonItems::ModFilesystem& modFS)
{
	LawLoader lawLoader;
	lawLoader.loadLaws(modFS);
	lawMapper.loadLawDefinitions(lawLoader.getLaws());
}

void V3::PoliticalManager::loadIGIdeologiesMapperRules(const std::filesystem::path& filePath)
{
	igIdeologiesMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadAIStrategies(const std::filesystem::path& filePath)
{
	aiStrategyMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadAISecretGoals(const std::filesystem::path& filePath)
{
	aiSecretGoalMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadCharacterTraitMapperRules(const std::filesystem::path& filePath)
{
	characterTraitMapper.loadMappingRules(filePath);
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

void V3::PoliticalManager::setupLaws(const mappers::CultureMapper& cultureMapper)
{
	Log(LogLevel::Info) << "-> Setting up laws for landed EU5 countries.";
	auto counter = 0;
	std::map<std::string, int> lawCounter; // for the forums.
	for (const auto& country: countries | std::views::values)
	{
		if (!TechValues::isValidCountryForTechConversion(*country))
			continue;

		// Who we are decides whether we have castes or an edo system, and with them, law groups for them.
		country->determineSocialHierarchy(cultureMapper);

		// ORDER matters! We can set some laws without having other blocking them if we set them first.
		// We go by what's *important*. Political first!
		grantLawFromGroup("lawgroup_governance_principles", country);
		grantLawFromGroup("lawgroup_distribution_of_power", country);
		grantLawFromGroup("lawgroup_slavery", country);
		grantLawFromGroup("lawgroup_citizenship", country);
		if (country->getProcessedData().socialHierarchy == "british_indian_caste_system")
			grantLawFromGroup("lawgroup_caste_hegemony", country);
		if (country->getProcessedData().socialHierarchy == "edo_system")
			grantLawFromGroup("lawgroup_edo_social_system", country);
		grantLawFromGroup("lawgroup_education_system", country); // exception to the rule, education is important to block serfdoms and other problematic reforms.
		grantLawFromGroup("lawgroup_land_reform", country);
		grantLawFromGroup("lawgroup_colonization", country);
		grantLawFromGroup("lawgroup_church_and_state", country);
		grantLawFromGroup("lawgroup_economic_system", country);
		grantLawFromGroup("lawgroup_bureaucracy", country);
		grantLawFromGroup("lawgroup_army_model", country);
		if (country->isCoastal()) // the game hides this group from the landlocked.
			grantLawFromGroup("lawgroup_navy_model", country);
		grantLawFromGroup("lawgroup_taxation", country);
		grantLawFromGroup("lawgroup_trade_policy", country);
		grantLawFromGroup("lawgroup_internal_security", country);
		grantLawFromGroup("lawgroup_migration", country);
		grantLawFromGroup("lawgroup_policing", country);
		grantLawFromGroup("lawgroup_rights_of_women", country);
		// Social LAST.
		grantLawFromGroup("lawgroup_labor_rights", country);
		grantLawFromGroup("lawgroup_labour_associations", country);
		grantLawFromGroup("lawgroup_childrens_rights", country);
		grantLawFromGroup("lawgroup_free_speech", country);
		grantLawFromGroup("lawgroup_health_system", country);
		grantLawFromGroup("lawgroup_welfare", country);
		++counter;

		// Laws are set, figure out which institutions our laws have
		setupInstitutions(country);

		for (const auto& law: country->getProcessedData().laws)
			++lawCounter[law];
	}
	Log(LogLevel::Info) << "<> " << counter << " countries codified.";
	for (const auto& [law, count]: lawCounter)
		Log(LogLevel::Debug) << "<> " << law << ": " << count;
}

void V3::PoliticalManager::setupInstitutions(const std::shared_ptr<Country>& country) const
{
	for (const auto& law: country->getProcessedData().laws)
	{
		if (!lawMapper.getLaws().contains(law))
			continue; // A law someone set without a definition. We warned about it when mapping.
		if (const auto& institution = lawMapper.getLaws().at(law).institution; !institution.empty())
		{
			// EU4ToVic3 boosted schools to 3 to generate starting literacy. Our literacy is EU5's, and investment costs money every week,
			// so everyone starts at 1.
			country->addInstitution(institution, 1);
		}
	}
}

void V3::PoliticalManager::grantLawFromGroup(const std::string& lawGroup, const std::shared_ptr<Country>& country) const
{
	if (const auto law = lawMapper.grantLawFromGroup(lawGroup, *country); law)
	{
		country->addLaw(*law);

		// Knowing what's discrimination level in a country is relevant when incorporating or not incorporating states.
		if (lawGroup == "lawgroup_citizenship")
		{
			ProcessedData::DISCRIMINATION_LEVEL discrimination;
			if (*law == "law_ethnostate")
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::Ethnostate;
			else if (*law == "law_national_supremacy")
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::National_Supremacy;
			else if (*law == "law_racial_segregation")
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::Racial_Segregation;
			else if (*law == "law_cultural_exclusion")
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::Cultural_Exclusion;
			else if (*law == "law_multicultural")
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::Multicultural;
			else
				discrimination = ProcessedData::DISCRIMINATION_LEVEL::Unknown;

			country->setDiscriminationLevel(discrimination);
		}
	}
}

void V3::PoliticalManager::alterIGIdeologies(const mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Altering IG Ideologies.";
	auto counter = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto igMods = igIdeologiesMapper.getIGIdeologyMods(*country, cultureMapper, religionMapper, clayManager);
		if (!igMods.empty())
		{
			++counter;
			country->setIGIdeologyModifiers(igMods);
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " countries had IGs altered.";
}

void V3::PoliticalManager::generateAIStrategies(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Generating AI Strategies.";
	size_t counter = 0;

	for (const auto& country: countries | std::views::values)
	{
		if (!country->getSourceCountry() || country->getProcessedData().type == "decentralized" || country->getSubStates().empty())
			continue;

		country->setAdmStrategies(aiStrategyMapper.getAdmStrategies(*country, clayManager));
		country->setDipStrategies(aiStrategyMapper.getDipStrategies(*country, clayManager));
		country->setPolStrategies(aiStrategyMapper.getPolStrategies(*country, clayManager));

		counter += country->getProcessedData().admStrategies.size() + country->getProcessedData().dipStrategies.size() +
					  country->getProcessedData().polStrategies.size();
	}
	Log(LogLevel::Info) << "<> Generated a total of " << counter << " strategies.";
}

void V3::PoliticalManager::generateAISecretGoals(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Generating AI Secret Goals.";
	auto counter = 0;

	std::vector<std::shared_ptr<Country>> neededCountries;

	for (const auto& country: countries | std::views::values)
	{
		if (!country->getSourceCountry() || country->getProcessedData().type == "decentralized" || country->getSubStates().empty())
			continue;
		neededCountries.emplace_back(country);
	}

	// O(n^2), but... no other way to do it.
	for (const auto& country: neededCountries)
		for (const auto& target: neededCountries)
		{
			if (country->getTag() == target->getTag())
				continue;
			// "none" is what the game assumes anyway. With a thousand countries we'd be writing a million of them.
			if (const auto goal = aiSecretGoalMapper.matchSecretGoal(*country, *target, clayManager); goal && *goal != "none")
			{
				country->addGoal(target->getTag(), *goal);
				++counter;
			}
		}

	Log(LogLevel::Info) << "<> Generated a total of " << counter << " secret goals.";
}

void V3::PoliticalManager::convertCharacters(const date& conversionDate,
	 const Configuration::STARTDATE startDate,
	 const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	Log(LogLevel::Info) << "-> Importing Characters.";
	auto counter = 0;

	float ageShift = 0; // how much do we shift the character's ages forward? We don't want a bunch of 500-year olds.
	if (startDate == Configuration::STARTDATE::Vanilla)
		ageShift = static_cast<float>(date("1836.1.1").diffInYears(conversionDate));

	for (const auto& country: countries | std::views::values)
	{
		if (!TechValues::isValidCountryForTechConversion(*country))
			continue;
		country->convertCharacters(characterTraitMapper,
			 ageShift,
			 clayManager,
			 cultureMapper,
			 religionMapper,
			 cultureLoader,
			 religionLoader,
			 eu5LocLoader,
			 conversionDate);
		counter += static_cast<int>(country->getProcessedData().characters.size());
	}
	Log(LogLevel::Info) << "<> Imported " << counter << " Characters. Some died along the way. We buried those.";
	Log(LogLevel::Debug) << "You won't find the corpses.";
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
