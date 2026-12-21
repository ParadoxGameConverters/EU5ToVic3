#include "PoliticalManager.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/Province.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "Country/Country.h"
#include "CountryManager/EU5Country.h"
#include "CultureMapper/CultureMapper.h"
#include "DiplomacyManager/EU5Agreement.h"
#include "Loaders/CountryDefinitionLoader/CountryDefinitionLoader.h"
#include "Loaders/LawLoader/LawLoader.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "Log.h"
#include "Mappers/CountryMapper/CountryMapper.h"
#include "PoliticalManager/TechValues/TechValues.h"
#include "PopManager/PopManager.h"
#include "PopManager/Pops/Pop.h"
#include "WarManager/EU5War.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <ranges>

namespace
{
// Westernization measures tech deficit against the leading pack: the most advanced tenth of the world's people.
constexpr double LEADING_PACK_SHARE = 0.1;

// The literacy effects we write only seed the game's setup. Vic3 then works literacy out from education access, which comes from a schools
// law and the level of its institution, and without schools its peasants and laborers end up under 10% literate, whatever we wrote.
// Countries above this get schools, at full investment.
constexpr double LITERATE_COUNTRY = 0.15;

// Vic3 1.15 subject pact types. Colonies, chartered companies and crown lands are subjects as much as puppets and vassals.
const std::set<std::string> subjectTypes =
	 {"dominion", "protectorate", "tributary", "personal_union", "puppet", "vassal", "colony", "chartered_company", "crown_land"};

// Subjects that may start diplomatic plays of their own: can_start_own_diplomatic_plays = yes in Vic3 1.15's common/subject_types.
const std::set<std::string> subjectTypesStartingPlays = {"protectorate", "tributary", "dominion", "chartered_company"};

// Treaty articles we make (common/treaty_articles), and whether they're mutual (true) or directed (false). Not really worth the trouble to
// put in a config file.
const std::map<std::string, bool> treatyArticles = {{"alliance", true},
	 {"defensive_pact", true},
	 {"guarantee_independence", false},
	 {"military_access", false}};
// Their mutual_exclusions among themselves, and which of them is the stronger when two clash, strongest first.
const std::map<std::string, std::set<std::string>> articleExclusions = {{"alliance", {"defensive_pact", "guarantee_independence"}},
	 {"defensive_pact", {"alliance", "guarantee_independence"}},
	 {"guarantee_independence", {"alliance", "defensive_pact"}}};
const std::vector<std::string> articleStrength = {"alliance", "defensive_pact", "guarantee_independence"};
// Articles that exist only with some DLC (has_dlc_feature in their visible/possible), any one of the features will do. None of ours today,
// but this is where a mapping to, say, foreign investment rights would need it. Vanilla wraps such treaties in has_dlc_feature, and so do we.
const std::map<std::string, std::set<std::string>> articleDLCFeatures = {{"foreign_investment_rights", {"foreign_investment", "mp1_treaties"}},
	 {"non_colonization_agreement", {"mp1_treaties"}},
	 {"prohibit_trade_with_global_market", {"mp1_treaties"}},
	 {"acquire_monopoly_for_company", {"mp1_treaties"}},
	 {"no_tariffs", {"mp1_treaties"}},
	 {"no_subventions", {"mp1_treaties"}},
	 {"amend_succession", {"ip4_content"}},
	 {"ship_transfer", {"ep2_content"}},
	 {"non_piracy_agreement", {"ep2_content"}},
	 {"abandon_piracy", {"ep2_content"}}};
// EU5 pacts last until broken, but a treaty needs a binding period. Short enough that anyone can walk away soon after 1836, if they've been
// at it since 1337 they can walk away right away.
constexpr int TREATY_BINDING_YEARS = 5;

// Power bloc identity -> its primary principle at level 1 (Vic3 1.15 power_bloc_principle_groups: primary_for_identity), and a second
// principle that only Sphere of Influence owners get (has_dlc_feature = power_bloc_features), the way vanilla history does it.
const std::map<std::string, std::pair<std::string, std::string>> blocPrinciples = {
	 {"identity_sovereign_empire", {"principle_vassalization_1", "principle_defensive_cooperation_1"}},
	 {"identity_military_treaty_organization", {"principle_defensive_cooperation_1", "principle_aggressive_coordination_1"}},
	 {"identity_religious", {"principle_divine_economics_1", "principle_sacred_civics_1"}},
	 {"identity_trade_league", {"principle_internal_trade_1", "principle_external_trade_1"}},
	 {"identity_ideological_union", {"principle_creative_legislature_1", "principle_ideological_truth_1"}}};
const std::set<std::string> blocLocalizations =
	 {"braz_por", "english", "french", "german", "japanese", "korean", "polish", "russian", "simp_chinese", "spanish", "turkish"};
} // namespace

double V3::PoliticalManager::determineLeadingPackTech(std::vector<std::pair<double, double>> techsAndPopulations)
{
	/* The single best is no measure of the world. In EU5 that's a one-province bishopric or imperial city that researches like
	 * mad: by 1782 the Papacy had 580 advance points while France had 400, and there are dozens of such minors. Counting countries doesn't
	 * help, the top tenth of them is still all minors. Counting people does. We go down from the most advanced until we have a tenth of
	 * the world's people, and that's the bar. Anyone above it is as good as the leader.
	 */
	if (techsAndPopulations.empty())
		return 0;
	std::ranges::sort(techsAndPopulations, std::greater{});
	const auto totalPopulation = std::accumulate(techsAndPopulations.begin(), techsAndPopulations.end(), 0.0, [](double sum, const auto& entry) {
		return sum + entry.second;
	});
	if (totalPopulation <= 0)
		return techsAndPopulations.front().first; // Nobody to count. The leader it is.

	auto population = 0.0;
	for (const auto& [techs, countryPopulation]: techsAndPopulations)
	{
		population += countryPopulation;
		if (population >= totalPopulation * LEADING_PACK_SHARE)
			return techs;
	}
	return techsAndPopulations.back().first;
}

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

void V3::PoliticalManager::loadColonialTagMapperRules(const std::filesystem::path& filePath)
{
	colonialTagMapper.loadMappingRules(filePath);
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
	 const LocalizationLoader& v3LocLoader,
	 const EU5::EU5LocalizationLoader& eu5LocLoader,
	 const bool downTiers) const
{
	Log(LogLevel::Info) << "-> Converting countries.";
	auto decentralizedCounter = 0;
	auto vanillaCounter = 0;
	auto eu5Counter = 0;
	auto colorless = 0;
	auto nameless = 0;
	auto religionFallbacks = 0;
	auto religionless = 0;
	auto cultureFallbacks = 0;
	auto cultureless = 0;

	for (const auto& [tag, country]: countries)
	{
		// this is a freshly-generated decentralized country with no source data whatsoever.
		if (!country->getVanillaData() && !country->getSourceCountry() && country->getProcessedData().type == "decentralized")
		{
			country->generateDecentralizedData(v3LocLoader, eu5LocLoader);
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
			country
				 ->convertFromEU5Country(clayManager, cultureMapper, religionMapper, cultureLoader, religionLoader, ideaEffectMapper, countryTierMapper, downTiers);
			++eu5Counter;
			const auto& gaps = country->getConversionGaps();
			colorless += gaps.colorless;
			nameless += gaps.nameless;
			religionFallbacks += gaps.religionFallback;
			religionless += gaps.religionless;
			cultureFallbacks += gaps.cultureFallback;
			cultureless += gaps.cultureless;
		}

		else
			Log(LogLevel::Warning) << "Country " << tag << " has no known sources! Not importing!";
	}

	Log(LogLevel::Info) << "<> Converted " << eu5Counter << " EU5 countries, " << vanillaCounter << " vanilla-only countries and " << decentralizedCounter
							  << " generated decentralized countries.";
	if (colorless > 0)
		Log(LogLevel::Warning) << colorless << " EU5 countries have no color. Painted them ourselves.";
	if (nameless > 0)
		Log(LogLevel::Warning) << nameless << " EU5 countries have no name in any language. They go by their tags.";
	if (religionFallbacks > 0)
		Log(LogLevel::Warning) << religionFallbacks << " countries have no religion that maps. They took their people's or vanilla's.";
	if (religionless > 0)
		Log(LogLevel::Warning) << religionless << " countries have no religion at all.";
	if (cultureFallbacks > 0)
		Log(LogLevel::Warning) << cultureFallbacks << " countries have no primary culture that maps. They took their people's or vanilla's.";
	if (cultureless > 0)
		Log(LogLevel::Warning) << cultureless << " countries have no culture at all.";
}

void V3::PoliticalManager::determineAndApplyWesternization(const mappers::CultureMapper& cultureMapper, const Configuration::EUROCENTRISM eurocentrism)
{
	Log(LogLevel::Info) << "-> Determining Westernization.";
	double topInstitutions = 0;
	std::vector<std::pair<double, double>> landedTechs; // techs, population

	// Determine top tech/institutions.
	for (const auto& country: countries | std::views::values)
	{
		if (!country->getSourceCountry())
			continue; // we need only eu5 imports
		const auto& sourceCountry = country->getSourceCountry();
		if (sourceCountry->getLocations().empty())
			continue; // dead nations are stuck.
		landedTechs.emplace_back(country->getTotalTechs(), std::max(sourceCountry->getPopulation(), 0.0));
		const auto currInstitutions = static_cast<double>(sourceCountry->getInstitutions().size());
		if (currInstitutions > topInstitutions)
			topInstitutions = currInstitutions;
	}
	const auto topTech = determineLeadingPackTech(landedTechs);
	Log(LogLevel::Info) << "<> The leading pack stands at " << topTech << " techs, " << topInstitutions << " institutions.";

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

void V3::PoliticalManager::attemptColonialTagReplacement(const mappers::ColonialRegionMapper& colonialRegionMapper, const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Attempting colonial tag replacement.";

	std::map<std::string, std::string> tagsToUpdate; // new->old
	std::set<std::string> reservedTags;					 // set aside for renamed colonies, see below.

	std::vector<std::pair<std::string, std::shared_ptr<Country>>> colonies;
	for (const auto& [tag, country]: countries)
	{
		if (!TechValues::isValidCountryForTechConversion(*country))
			continue;
		if (!country->getSourceCountry()->isColony())
			continue;

		// EU5 colonies come with AAA56-style tags, and those that a mapping sent to a canonical Vic3 tag stay there. We only replace
		// generated Vic3 tags. We don't want to delete canonical vic3 countries!
		if (!countryMapper || !countryMapper->tagIsDynamic(tag))
			continue;
		colonies.emplace_back(tag, country);
	}

	// Six colonies around Quebec can't all be Quebec. The biggest gets first pick, and the others take whatever fits them next.
	std::ranges::stable_sort(colonies, [](const auto& lhs, const auto& rhs) {
		return lhs.second->getSubStates().size() > rhs.second->getSubStates().size();
	});
	for (const auto& [tag, country]: colonies)
	{
		for (const auto& candidate: colonialTagMapper.getColonialTagCandidates(*country, colonialRegionMapper, clayManager))
		{
			if (!isValidForColonialReplacement(candidate) || tagsToUpdate.contains(candidate) || reservedTags.contains(candidate))
				continue;

			// A colony the player renamed, still under its overlord, is no longer Quebec or Mexico but whatever they called it. It keeps
			// its tag and its name, and Quebec waits for it: should it break free, a decision lets it become Quebec.
			if (country->getSourceCountry()->hasCustomName() && !country->getSourceCountry()->getOverlord().empty())
			{
				reservedTags.emplace(candidate);
				colonialRenames.emplace(tag, candidate);
			}
			else
			{
				tagsToUpdate.emplace(candidate, tag);
			}
			break;
		}
	}

	for (const auto& [replacement, tag]: tagsToUpdate)
		changeTag(replacement, tag);

	Log(LogLevel::Info) << "<> Swapped " << tagsToUpdate.size() << " of " << colonies.size() << " colonies for colonial tags, and set " << colonialRenames.size()
							  << " aside for renamed colonies.";
}

void V3::PoliticalManager::generateSecessionNations(const ClayManager& clayManager,
	 const mappers::CultureMapper& cultureMapper,
	 const LocalizationLoader& v3LocLoader,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& deadCountries)
{
	Log(LogLevel::Info) << "-> Founding nations for homelands nobody speaks for.";
	if (!countryMapper)
	{
		Log(LogLevel::Error) << "Founding secession nations without a country mapper? Can't hand out tags!";
		return;
	}

	const auto census = takeCultureCensus(clayManager);
	const auto culturesWithNations = getCulturesWithNations();
	auto founded = 0;
	auto named = 0;
	for (const auto& [culture, homelandStates]: getHomelandStates(clayManager))
	{
		// A homeland nobody of that culture lives in any more has nobody to break away.
		if (culturesWithNations.contains(culture) || !census.people.contains(culture))
			continue;
		const auto& deadNation = findDeadNation(culture, cultureMapper.getCultureRecord(), deadCountries);
		foundSecessionNation(culture, homelandStates, deadNation, census, clayManager, cultureMapper, v3LocLoader);
		++founded;
		if (deadNation)
			++named;
	}

	Log(LogLevel::Info) << "<> Founded " << founded << " nations, " << named << " of them after a dead EU5 country.";
}

V3::PoliticalManager::CultureCensus V3::PoliticalManager::takeCultureCensus(const ClayManager& clayManager)
{
	CultureCensus census;
	for (const auto& [stateName, state]: clayManager.getStates())
		for (const auto& subState: state->getSubStates())
			for (const auto& pop: subState->getSubStatePops().getPops())
			{
				census.people[pop.getCulture()][stateName] += pop.getSize();
				census.religions[pop.getCulture()][pop.getReligion()] += pop.getSize();
				census.stateTotals[stateName] += pop.getSize();
			}
	return census;
}

std::set<std::string> V3::PoliticalManager::getCulturesWithNations() const
{
	// Landless ones count too: dead vanilla nations still stand for their cultures. Decentralized ones don't, Vic3 won't rally behind them.
	std::set<std::string> cultures;
	for (const auto& country: countries | std::views::values)
		if (country->getProcessedData().type != "decentralized")
			cultures.insert(country->getProcessedData().cultures.begin(), country->getProcessedData().cultures.end());
	return cultures;
}

std::map<std::string, std::vector<std::string>> V3::PoliticalManager::getHomelandStates(const ClayManager& clayManager)
{
	std::map<std::string, std::vector<std::string>> homelandStates;
	for (const auto& [stateName, state]: clayManager.getStates())
		for (const auto& culture: state->getHomelands())
			homelandStates[culture].push_back(stateName);
	return homelandStates;
}

std::shared_ptr<EU5::Country> V3::PoliticalManager::findDeadNation(const std::string& culture,
	 const std::map<std::string, std::set<std::string>>& cultureRecord,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& deadCountries)
{
	// A dead EU5 country whose primary culture became ours and nothing else. A culture that became others too would name a settler nation after
	// the old country: in the 1828 save a dead Cordoba (CRD) named the Iberian neo-culture of Santa Catarina. Of several, the grandest EU5 rank
	// wins, then the first tag. Nameless ones would lend us nothing.
	std::shared_ptr<EU5::Country> found;
	for (const auto& deadCountry: deadCountries | std::views::values)
	{
		if (!deadCountry || deadCountry->getAllNameLocalizations().empty())
			continue;
		const auto& recordItr = cultureRecord.find(deadCountry->getPrimaryCulture());
		if (recordItr == cultureRecord.end() || recordItr->second != std::set{culture})
			continue;
		if (!found || getRankWeight(deadCountry->getCountryRank()) > getRankWeight(found->getCountryRank()))
			found = deadCountry;
	}
	return found;
}

int V3::PoliticalManager::getRankWeight(const std::string& rank)
{
	if (rank == "rank_empire")
		return 4;
	if (rank == "rank_kingdom")
		return 3;
	if (rank == "rank_duchy")
		return 2;
	if (rank == "rank_county")
		return 1;
	return 0;
}

std::string V3::PoliticalManager::getSecessionTag(const std::shared_ptr<EU5::Country>& deadNation) const
{
	// A dead EU5 country's tag goes through country_mappings.txt like a living one's would. Not if a living EU5 country has its tag (and
	// mapping) now, and not onto a vanilla country nobody took: its definition still speaks for its own culture.
	if (!deadNation || countryMapper->getV3Tag(deadNation->getTag()))
		return countryMapper->requestNewV3Tag();
	const auto& tag = countryMapper->assignV3TagToEU5Country(deadNation);
	if (!countries.contains(tag))
		return tag;
	const auto& newTag = countryMapper->requestNewV3Tag();
	countryMapper->relink(deadNation->getTag(), tag, newTag);
	return newTag;
}

void V3::PoliticalManager::foundSecessionNation(const std::string& culture,
	 const std::vector<std::string>& homelandStates,
	 const std::shared_ptr<EU5::Country>& deadNation,
	 const CultureCensus& census,
	 const ClayManager& clayManager,
	 const mappers::CultureMapper& cultureMapper,
	 const LocalizationLoader& v3LocLoader)
{
	// The capital is the homeland state with most of its people; on a tie the first by name, so every run founds the same.
	const auto& statePeople = census.people.at(culture);
	auto capital = homelandStates.front();
	long long capitalPeople = -1;
	for (const auto& state: homelandStates)
	{
		const auto& peopleItr = statePeople.find(state);
		if (const auto people = peopleItr != statePeople.end() ? peopleItr->second : 0; people > capitalPeople)
		{
			capital = state;
			capitalPeople = people;
		}
	}

	const auto tag = getSecessionTag(deadNation);
	auto country = std::make_shared<Country>();
	country->setTag(tag);

	ProcessedData data;
	data.cultures.emplace(culture);
	data.type = secessionNationMapper.getType(clayManager, capital);
	data.capitalStateName = capital;
	const auto& religions = census.religions.at(culture);
	data.religion = std::ranges::max_element(religions, [](const auto& lhs, const auto& rhs) {
		return lhs.second < rhs.second;
	})->first;
	country->setProcessedData(data);

	// Without a dead country to go by, the nation is named after its capital, and the culture is its adjective: Catalonia, Catalan.
	std::string adjective = culture;
	std::optional<commonItems::Color> color;
	if (const auto& defItr = cultureMapper.getV3CultureDefinitions().find(culture); defItr != cultureMapper.getV3CultureDefinitions().end())
	{
		color = defItr->second.color;
		if (const auto& locItr = defItr->second.locBlock.find("english"); locItr != defItr->second.locBlock.end())
			adjective = locItr->second;
	}
	if (const auto& loc = v3LocLoader.getLocForKey(culture, "english"); loc && !loc->empty())
		adjective = *loc;
	const auto& name = v3LocLoader.getLocForKey(capital, "english").value_or(capital);
	country->generateSecessionNationData(deadNation, countryTierMapper, homelandStates.size(), name, adjective, color);

	// Every homeland state goes with it as a whole when released, also the parts nobody owns.
	std::set<std::string> provinceIDs;
	for (const auto& state: homelandStates)
		for (const auto& [provinceID, province]: clayManager.getStates().at(state)->getProvinces())
			if (province && !province->isSea() && !province->isLake())
				provinceIDs.emplace(provinceID);
	country->addUnownedProvinces(provinceIDs);

	Log(LogLevel::Debug) << "Founded " << tag << " (" << country->getName("english") << ") for " << culture << ", " << data.type << ", capital " << capital
								<< ", " << homelandStates.size() << " homeland states" << (deadNation ? ", after dead EU5 " + deadNation->getTag() : "") << ".";
	countries.emplace(tag, country);
}

void V3::PoliticalManager::setupTech()
{
	Log(LogLevel::Info) << "-> Setting up tech for landed EU5 countries.";

	/* Techs handed out purely by rank would give the world's best everything tech_setup.txt has, whatever the year, and early conversions
	 * railways and factories nobody could staff or pay for. EU5 knows how far along a country really is - the age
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
		country->setProductionTechPercentile(productionScore); // the economy sizes industry by it.
		++counter;
	}

	Log(LogLevel::Info) << "<> " << counter << " countries initialized.";
}

std::set<std::string> V3::PoliticalManager::getDecentralizedProvinces() const
{
	std::set<std::string> decentralizedProvinces;
	for (const auto& country: countries | std::views::values)
		if (country->getProcessedData().type == "decentralized")
			for (const auto& subState: country->getSubStates())
				for (const auto& provinceID: subState->getProvinceIDs())
					decentralizedProvinces.emplace(provinceID);
	return decentralizedProvinces;
}

// Frontier colonization wants decentralized lands next door: next to any state if we're a colony, otherwise next to a homeland of our
// cultures.
bool V3::PoliticalManager::bordersDecentralizedLands(const Country& country,
	 const ClayManager& clayManager,
	 const std::set<std::string>& decentralizedProvinces)
{
	const auto& data = country.getProcessedData();
	return std::ranges::any_of(country.getSubStates(), [&](const auto& subState) {
		const auto& homelands = subState->getHomeState()->getHomelands();
		if (data.type != "colonial" && std::ranges::none_of(data.cultures, [&](const auto& culture) {
				 return homelands.contains(culture);
			 }))
			return false;
		return std::ranges::any_of(subState->getProvinceIDs(), [&](const auto& provinceID) {
			return std::ranges::any_of(clayManager.getProvinceNeighbors(provinceID), [&](const auto& neighbor) {
				return decentralizedProvinces.contains(neighbor);
			});
		});
	});
}

void V3::PoliticalManager::setupLaws(const mappers::CultureMapper& cultureMapper, const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Setting up laws for landed EU5 countries.";
	auto counter = 0;
	std::map<std::string, int> lawCounter; // how many countries got each law, for the log.
	const auto decentralizedProvinces = getDecentralizedProvinces();

	for (const auto& country: countries | std::views::values)
	{
		if (!TechValues::isValidCountryForTechConversion(*country))
			continue;

		// Who we are decides whether we have castes or an edo system, and with them, law groups for them.
		country->determineSocialHierarchy(cultureMapper);
		// Where we are decides some laws too. The game keeps peasant proprietorship from colonial countries (colonies and dominions)
		// and from the new world.
		const auto& capital = country->getProcessedData().capitalStateName;
		country->setOldWorld(
			 country->getProcessedData().type != "colonial" && (capital.empty() || clayManager.stateIsInRegion(capital, "geographic_region_old_world")));
		// And whether we border decentralized lands, which frontier colonization wants.
		country->setFrontier(bordersDecentralizedLands(*country, clayManager, decentralizedProvinces));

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
			// Schools at full investment is what makes literate pops at game start. Everything else, and schools of the illiterate, start
			// at 1, as investment costs money every week.
			if (institution == "institution_schools" && country->getProcessedData().literacy >= LITERATE_COUNTRY)
				country->addInstitution(institution, 3);
			else
				country->addInstitution(institution, 1);
		}
	}
}

void V3::PoliticalManager::grantLawFromGroup(const std::string& lawGroup, const std::shared_ptr<Country>& country) const
{
	auto law = lawMapper.grantLawFromGroup(lawGroup, *country);

	// EU5 policies rarely speak of schools, so most literate countries would get none, and with them no literacy. Those get the church's
	// schools: the cheapest ones, and what most of the literate world had in the early 1800s.
	if (lawGroup == "lawgroup_education_system" && (!law || *law == "law_no_schools") && country->getProcessedData().literacy >= LITERATE_COUNTRY &&
		 lawMapper.canGrantLaw("law_religious_schools", *country))
		law = "law_religious_schools";

	if (law)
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

void V3::PoliticalManager::loadDiplomaticMapperRules(const std::filesystem::path& filePath)
{
	diplomaticMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadDiplomaticMapperRules(std::istream& theStream)
{
	diplomaticMapper.loadMappingRules(theStream);
}

void V3::PoliticalManager::loadCasusBelliMapperRules(const std::filesystem::path& filePath)
{
	casusBelliMapper.loadMappingRules(filePath);
}

void V3::PoliticalManager::loadCasusBelliMapperRules(std::istream& theStream)
{
	casusBelliMapper.loadMappingRules(theStream);
}

void V3::PoliticalManager::loadSecessionNationMapperRules(const std::filesystem::path& filePath)
{
	secessionNationMapper.loadSecessionNations(filePath);
}

void V3::PoliticalManager::loadSecessionNationMapperRules(std::istream& theStream)
{
	secessionNationMapper.loadSecessionNations(theStream);
}

void V3::PoliticalManager::convertDiplomacy(const std::vector<EU5::Agreement>& eu5Agreements, const date& conversionDate)
{
	Log(LogLevel::Info) << "-> Transcribing diplomatic agreements.";

	// Subjects first. Treaties want to know who's whose subject, and a country can have but one overlord.
	std::vector<EU5::Agreement> subjectAgreements;
	std::vector<EU5::Agreement> otherAgreements;
	for (const auto& agreement: eu5Agreements)
	{
		const auto& newType = diplomaticMapper.getAgreementType(agreement.getAgreementType());
		if (newType && (subjectTypes.contains(*newType) || *newType == "power_bloc"))
			subjectAgreements.emplace_back(agreement);
		else
			otherAgreements.emplace_back(agreement);
	}

	auto doubleSubjects = 0;
	auto landlessAgreements = 0;
	auto decentralizedAgreements = 0;
	auto skippedArticles = 0;
	std::set<std::string> unknownTypes;
	for (const auto& eu5AgreementList: {subjectAgreements, otherAgreements})
		for (const auto& agreement: eu5AgreementList)
		{
			const auto& EU5Tag1 = agreement.getFirstTag();
			auto ifV3Tag1 = countryMapper->getV3Tag(EU5Tag1);
			if (!ifV3Tag1)
				continue;
			auto V3Tag1 = *ifV3Tag1;

			const auto& EU5Tag2 = agreement.getSecondTag();
			auto ifV3Tag2 = countryMapper->getV3Tag(EU5Tag2);
			if (!ifV3Tag2)
				continue;
			auto V3Tag2 = *ifV3Tag2;

			const auto& country1 = countries.find(V3Tag1);
			const auto& country2 = countries.find(V3Tag2);
			if (country1 == countries.end())
			{
				Log(LogLevel::Warning) << "Vic3 country " << V3Tag1 << " used in diplomatic agreement doesn't exist";
				continue;
			}
			if (country2 == countries.end())
			{
				Log(LogLevel::Warning) << "Vic3 country " << V3Tag2 << " used in diplomatic agreement doesn't exist";
				continue;
			}
			if (V3Tag1 == V3Tag2)
				continue; // Nobody gets to be their own vassal.

			// Don't create for/with nations that didn't survive province conversion!
			if (country1->second->getSubStates().empty() || country2->second->getSubStates().empty())
			{
				++landlessAgreements;
				continue;
			}
			// Decentralized nations do no diplomacy in Vic3. Whatever EU5 had them sign, they've forgotten.
			if (country1->second->getProcessedData().type == "decentralized" || country2->second->getProcessedData().type == "decentralized")
			{
				++decentralizedAgreements;
				continue;
			}

			auto& r1 = country1->second->getRelation(V3Tag2); // relation TO target
			auto& r2 = country2->second->getRelation(V3Tag1); // relation TO source

			Agreement newAgreement;
			newAgreement.first = V3Tag1;
			newAgreement.second = V3Tag2;
			newAgreement.start_date = agreement.getStartDate();
			if (newAgreement.start_date.getYear() <= 1)
				newAgreement.start_date = conversionDate; // EU5 dates its pacts only sometimes.

			// translate eu5 to vic3 agreement.
			if (const auto& newType = diplomaticMapper.getAgreementType(agreement.getAgreementType()); newType)
				newAgreement.type = *newType;
			else if (!diplomaticMapper.isKnown(agreement.getAgreementType()))
				unknownTypes.emplace(agreement.getAgreementType());

			// boost relations.
			const auto boost = diplomaticMapper.getRelationshipBoost(agreement.getAgreementType());
			r1.increaseRelations(boost);
			r2.increaseRelations(boost);

			// fix specifics
			if (newAgreement.type == "vassal")
			{
				// Watch for westernization!
				if (country1->second->getProcessedData().type != "unrecognized")
					newAgreement.type = "puppet";
			}
			if (newAgreement.type == "puppet" || newAgreement.type == "dominion")
			{
				// Watch for westernization!
				if (country1->second->getProcessedData().type == "unrecognized")
					newAgreement.type = "vassal";
			}
			if (newAgreement.type == "tributary")
			{
				// Watch for westernization!
				if (country1->second->getProcessedData().type != "unrecognized")
					newAgreement.type = "protectorate";
			}
			if (newAgreement.type == "protectorate")
			{
				// Watch for westernization!
				if (country1->second->getProcessedData().type == "unrecognized")
					newAgreement.type = "tributary";
			}

			if (subjectTypes.contains(newAgreement.type))
			{
				// One overlord per subject in Vic3. In EU5 a union's junior partner can be someone's vassal on the side. First come, first served.
				if (!country2->second->getOverlord().empty())
				{
					Log(LogLevel::Debug) << V3Tag2 << " is already a subject of " << country2->second->getOverlord() << ", not making it a " << newAgreement.type
												<< " of " << V3Tag1 << " too.";
					++doubleSubjects;
					continue;
				}
				if (country1->second->getOverlord() == V3Tag2)
				{
					Log(LogLevel::Warning) << V3Tag1 << " and " << V3Tag2 << " would be each other's subjects. Not today.";
					++doubleSubjects;
					continue;
				}

				// For subjects, set libertyDesire, reduced by 50 because Vic3 default is 50. EU5 tells us one only sometimes.
				if (const auto& libertyDesire = country2->second->getSourceCountry()->getLibertyDesire(); libertyDesire)
					newAgreement.libertyDesire = *libertyDesire - 50;
				// and record overlordship locally for further use.
				country2->second->setOverlord(V3Tag1);
				// A union's junior partner or a crown land can't be a parliamentary republic in Vic3, which makes it a monarchy at start.
				if ((newAgreement.type == "personal_union" || newAgreement.type == "crown_land") && country2->second->hasLaw("law_parliamentary_republic"))
				{
					country2->second->removeLaw("law_parliamentary_republic");
					country2->second->addLaw("law_monarchy");
				}
				Log(LogLevel::Debug) << V3Tag2 << " (EU5 " << EU5Tag2 << ") becomes a " << newAgreement.type << " of " << V3Tag1 << " (EU5 " << EU5Tag1 << "), EU5 "
											<< agreement.getAgreementType() << ".";
			}

			if (treatyArticles.contains(newAgreement.type))
			{
				if (!addTreatyArticle(newAgreement))
					++skippedArticles;
				continue; // Treaties are no pacts.
			}

			// store agreement
			if (!newAgreement.type.empty())
				agreements.push_back(newAgreement);

			// PU fix - having same fellow in a PU leads to a CTD, so file a flag to delete ruler in PUs.
			if (newAgreement.type == "personal_union")
				country2->second->setDeleteRulerFlag();
		}

	// diplomatic_map.txt lists every EU5 agreement there is, if only to ignore it. One it doesn't list comes with a patch or a mod.
	if (!unknownTypes.empty())
	{
		for (const auto& unknownType: unknownTypes)
			Log(LogLevel::Debug) << "EU5 agreement " << unknownType << " is not in diplomatic_map.txt.";
		Log(LogLevel::Warning) << unknownTypes.size() << " EU5 agreement types are not in diplomatic_map.txt (" << *unknownTypes.begin()
									  << " and others). Dropped them.";
	}

	// Vic3's states are coarser than EU5's locations. Small countries get swallowed by their neighbors' substates, and their agreements with them.
	if (landlessAgreements > 0)
		Log(LogLevel::Info) << "<> " << landlessAgreements << " EU5 agreements involve countries that came out of conversion without land. Dropped them.";
	if (decentralizedAgreements > 0)
		Log(LogLevel::Info) << "<> " << decentralizedAgreements << " EU5 agreements involve countries that are decentralized in Vic3. Dropped them.";
	Log(LogLevel::Info) << "<> Transcribed " << agreements.size() << " agreements and " << treaties.size() << " treaties, dropped " << doubleSubjects
							  << " double subjects and " << skippedArticles << " treaty articles.";
}

bool V3::PoliticalManager::addTreatyArticle(const Agreement& agreement)
{
	const auto& country1 = countries.at(agreement.first);
	const auto& country2 = countries.at(agreement.second);

	// Alliances and their ilk end the moment one side becomes the other's subject, and subjects don't sign treaties of their own.
	if (!country1->getOverlord().empty() || !country2->getOverlord().empty())
		return false;

	// We don't ask for international_relations. Whatever was signed in EU5 stands, and if the
	// game thinks the signatories are too backward for it, it'll dissolve the treaty on its own. Adds a bit of dynamism.

	TreatyArticle newArticle;
	newArticle.article = agreement.type;
	if (!treatyArticles.at(agreement.type)) // directed
	{
		newArticle.source = agreement.first;
		newArticle.target = agreement.second;
	}

	// One treaty per pair of countries, whichever way around.
	const auto pair = std::minmax(agreement.first, agreement.second);
	auto treatyItr = std::ranges::find_if(treaties, [&pair](const Treaty& treaty) {
		return std::minmax(treaty.first, treaty.second) == pair;
	});
	if (treatyItr == treaties.end())
	{
		Treaty newTreaty;
		newTreaty.first = agreement.first;
		newTreaty.second = agreement.second;
		newTreaty.start_date = agreement.start_date;
		newTreaty.bindingYears = TREATY_BINDING_YEARS;
		treaties.emplace_back(newTreaty);
		treatyItr = std::prev(treaties.end());
	}
	auto& treaty = *treatyItr;

	if (std::ranges::find(treaty.articles, newArticle) != treaty.articles.end())
		return true; // Got that one already.

	// Mutually exclusive articles (mutual_exclusions in common/treaty_articles): the stronger one stays. An alliance is more than a defensive
	// pact, which is more than a guarantee.
	if (articleExclusions.contains(newArticle.article))
	{
		const auto& exclusions = articleExclusions.at(newArticle.article);
		for (const auto& article: treaty.articles)
			if (exclusions.contains(article.article) && getArticleStrength(article.article) <= getArticleStrength(newArticle.article))
				return false;
		std::erase_if(treaty.articles, [&exclusions](const TreatyArticle& article) {
			return exclusions.contains(article.article);
		});
	}

	if (articleDLCFeatures.contains(newArticle.article))
		treaty.dlcFeatures.insert(articleDLCFeatures.at(newArticle.article).begin(), articleDLCFeatures.at(newArticle.article).end());
	if (agreement.start_date < treaty.start_date)
		treaty.start_date = agreement.start_date;
	treaty.articles.emplace_back(newArticle);
	return true;
}

int V3::PoliticalManager::getArticleStrength(const std::string& article)
{
	// The place in the list, strongest first. An article that's not on it is weaker than all that are.
	return static_cast<int>(std::distance(articleStrength.begin(), std::ranges::find(articleStrength, article)));
}

void V3::PoliticalManager::createPowerBlocs()
{
	Log(LogLevel::Info) << "-> Creating Power Blocs.";

	// We ask if countries have subjects, and then make some determination based of their governing principles.
	// The major exception is HRE, which we utterly ignore in this context and throw them manually into separate power bloc.

	std::map<std::string, std::set<std::string>> ownerSubjects;
	std::map<std::string, std::set<std::string>> mergedOwnerSubjects;
	std::map<std::string, std::string> subjectOwner;
	auto blocSubjectTypes = subjectTypes;
	blocSubjectTypes.emplace("power_bloc");
	std::map<std::string, date> blocStartDates;

	for (const auto& agreement: agreements)
	{
		auto first = countries.at(agreement.first);
		auto second = countries.at(agreement.second);

		// skip anything to do with HREmembers. They can't be members of any bloc but HRE. Their subjects also are NOT in HRE unless they are HREmembers.
		if (first->getProcessedData().isHREmember || first->getProcessedData().isHREmperor)
			continue;
		if (second->getProcessedData().isHREmember || second->getProcessedData().isHREmperor)
			continue;

		if (blocSubjectTypes.contains(agreement.type))
		{
			if (!ownerSubjects.contains(agreement.first))
				ownerSubjects.emplace(agreement.first, std::set<std::string>{});
			ownerSubjects.at(agreement.first).emplace(agreement.second);
			subjectOwner.emplace(agreement.second, agreement.first);

			// As for dating, only update if it's older than the current one we're processing.
			if (!blocStartDates.contains(agreement.first))
				blocStartDates.emplace(agreement.first, agreement.start_date);
			// We're effectively saying the block started existing when the owner got its first subject, whomever it was.
			if (blocStartDates.at(agreement.first) > agreement.start_date)
				blocStartDates.at(agreement.first) = agreement.start_date;
		}
	}

	// For subject chains, we need to throw everything under the overlord, including the owners.
	for (const auto& [owner, subjects]: ownerSubjects)
	{
		if (subjectOwner.contains(owner))
		{
			// This nation is both a subject and an owner, possibly a colonial nation or PU having own vassals.
			auto overlord = subjectOwner.at(owner);

			// Throw both owner and its subjects under the overlord.
			if (!mergedOwnerSubjects.contains(overlord))
				mergedOwnerSubjects.emplace(overlord, std::set<std::string>{});
			mergedOwnerSubjects.at(overlord).emplace(owner);
			mergedOwnerSubjects.at(overlord).insert(subjects.begin(), subjects.end());
			if (!blocStartDates.contains(overlord))
				blocStartDates.emplace(overlord, blocStartDates.at(owner));
		}
		else
		{
			if (!mergedOwnerSubjects.contains(owner))
				mergedOwnerSubjects.emplace(owner, std::set<std::string>{});
			mergedOwnerSubjects.at(owner).insert(subjects.begin(), subjects.end());
		}
		// We'll be retaining the overlord's startDate of grabbing the original subject regardless of the subject's dates.
	}

	// Now throw everything into blocs.
	for (const auto& [overlord, subjects]: mergedOwnerSubjects)
	{
		auto owner = countries.at(overlord);
		// Ignore dead people, and those somebody else leads. Their chain went to the top already.
		if (owner->getSubStates().empty() || !owner->getSourceCountry() || subjectOwner.contains(overlord))
			continue;

		std::string identity;
		const auto& government = owner->getSourceCountry()->getGovernmentType();
		// Tribes or hordes and a GP?
		if ((government == "tribe" || government == "steppe_horde") && owner->getProcessedData().wasGP)
			identity = "identity_military_treaty_organization";
		// Monarchies to empires
		else if (government == "monarchy" && owner->getProcessedData().wasGP)
			identity = "identity_sovereign_empire";
		// Theologies to religious
		else if (government == "theocracy" && owner->getProcessedData().wasGP)
			identity = "identity_religious";
		// Republics to trade_leagues
		else if (government == "republic" && owner->getProcessedData().wasGP)
			identity = "identity_trade_league";

		// Overlord's block just wasn't good enough to become an actual block. This is fine.
		if (identity.empty())
			continue;

		// Fix leftover blockers.
		bool bail = false;
		owner->leaveIsolationism();
		for (const auto& tag: subjects)
		{
			auto subject = countries.at(tag);
			subject->leaveIsolationism();
			// Ignore dead people.
			if (subject->getSubStates().empty())
				bail = true;
		}
		if (bail)
			continue;

		const auto& [principle, dlcPrinciple] = blocPrinciples.at(identity);
		auto bloc = PowerBloc(overlord, subjects, identity, overlord + "_BLOC", principle, owner->getProcessedData().color, blocStartDates.at(overlord));
		bloc.dlcPrinciples.emplace(dlcPrinciple);

		// Let's briefly consider localization. In English only. Let's not even pretend we can dynamically generate bloc names for non-english.
		const auto locSuffix = generatePowerBlockSuffix(overlord, identity);
		for (const auto& locLanguage: blocLocalizations)
			bloc.localizations.emplace(locLanguage, owner->getAdjective("english") + " " + locSuffix);

		powerBlocs.emplace_back(bloc);
	}
	Log(LogLevel::Info) << "<> Crafted " << powerBlocs.size() << " power blocs.";
	// Onto HRE.
}

std::string V3::PoliticalManager::generatePowerBlockSuffix(const std::string& tag, const std::string& identity)
{
	std::vector<std::string> empireNames = {"Empire", "Imperium", "United Front", "Association", "Dominion", "Imperial Circle", "Grand Coalition", "Expanse"};
	std::vector<std::string> theocracyNames = {"Holy League", "Union", "Virtuous League", "Crusade", "League of the Faithful", "Harmony"};
	std::vector<std::string> republicanNames = {"Syndicate", "Convention", "Trade Pact", "Customs Group", "Financial Bloc", "Import Export"};
	std::vector<std::string> defensiveNames = {"Coalition", "Response Force", "Preventionist League", "Defensive Alliance", "Strategic Confederation"};
	std::vector<std::string> ideologicalNames = {"League for Truth", "Congress", "Normalization Pact", "Pacification League", "Convention"};

	if (tag.size() < 3)
		return "Joint Mass-Confederate Coalition of Force";
	// Why the hell not. I will die on this hill. (Unsigned, or a stray utf8 byte in a modded tag has us picking from below zero.)
	const auto pick = static_cast<unsigned char>(tag[0]) * 23 + static_cast<unsigned char>(tag[1]) * 13 + static_cast<unsigned char>(tag[2]) * 7 + 11;

	if (identity == "identity_sovereign_empire")
		return empireNames[pick % static_cast<int>(empireNames.size())];
	if (identity == "identity_religious")
		return theocracyNames[pick % static_cast<int>(theocracyNames.size())];
	if (identity == "identity_trade_league")
		return republicanNames[pick % static_cast<int>(republicanNames.size())];
	if (identity == "identity_military_treaty_organization")
		return defensiveNames[pick % static_cast<int>(defensiveNames.size())];
	if (identity == "identity_ideological_union")
		return ideologicalNames[pick % static_cast<int>(ideologicalNames.size())];

	return "Joint Mass-Confederate Coalition of Force";
}

void V3::PoliticalManager::createHREPowerBloc(const bool HREexists, const bool decentralized, const std::map<std::string, std::string>& HRELocalizations)
{
	Log(LogLevel::Info) << "-> Creating HREBloc.";

	if (!HREexists)
	{
		Log(LogLevel::Info) << "<> No HREmperor detected.";
		return;
	}

	std::set<std::string> members;
	std::string emperor;
	auto landlessMembers = 0;

	for (const auto& [tag, country]: countries)
	{
		// Ignore dead people.
		if (country->getSubStates().empty())
		{
			if (country->getProcessedData().isHREmember || country->getProcessedData().isHREmperor)
				++landlessMembers;
			continue;
		}
		if (country->getProcessedData().type == "decentralized")
			continue; // Tribes in the Empire? Not in Vic3.

		if (country->getProcessedData().isHREmperor)
		{
			emperor = tag;
			continue;
		}
		if (country->getProcessedData().isHREmember)
		{
			members.emplace(tag);
		}
	}

	if (landlessMembers > 0)
		Log(LogLevel::Info) << "<> " << landlessMembers << " HRE members came out of conversion without land. They're out of the Empire.";

	if (emperor.empty())
	{
		Log(LogLevel::Warning) << "<> HRE exists but no emperor? Bailing!";
		return;
	}

	// A subject goes wherever its overlord goes. Members whose overlord is outside the Empire follow their overlord out of it.
	std::erase_if(members, [this, &emperor](const std::string& tag) {
		const auto& overlord = countries.at(tag)->getOverlord();
		if (overlord.empty() || overlord == emperor || (countries.contains(overlord) && countries.at(overlord)->getProcessedData().isHREmember))
			return false;
		Log(LogLevel::Info) << "<> " << tag << " is in the HRE, but its overlord " << overlord << " isn't. It follows its overlord.";
		return true;
	});

	if (members.empty())
	{
		Log(LogLevel::Info) << "<> No HRE members means no HRE.";
		return;
	}

	std::string identity;
	std::string dlcPrinciple;
	if (decentralized)
	{
		identity = "identity_military_treaty_organization";
		dlcPrinciple = "principle_police_coordination_2"; // Landfriede, the Empire's public peace.
	}
	else
	{
		identity = "identity_sovereign_empire";
		dlcPrinciple = "principle_defensive_cooperation_2";
	}

	auto bloc = PowerBloc(emperor,
		 members,
		 identity,
		 "HOLY_ROMAN_EMPIRE_BLOC",
		 blocPrinciples.at(identity).first,
		 commonItems::Color(std::array<int, 3>{150, 177, 161}),
		 date("962.2.2"));
	bloc.dlcPrinciples.emplace(dlcPrinciple);
	// EU5 names the Empire in every language there is.
	for (const auto& locLanguage: blocLocalizations)
		if (HRELocalizations.contains(locLanguage))
			bloc.localizations.emplace(locLanguage, HRELocalizations.at(locLanguage));
		else if (HRELocalizations.contains("english"))
			bloc.localizations.emplace(locLanguage, HRELocalizations.at("english"));
		else
			bloc.localizations.emplace(locLanguage, "Holy Roman Empire");
	powerBlocs.emplace_back(bloc);

	Log(LogLevel::Info) << "<> HREBloc created, " << members.size() << " members, emperor " << emperor << ".";
}

void V3::PoliticalManager::convertRivals()
{
	Log(LogLevel::Info) << "-> Transcribing rivalries.";
	auto counter = 0;

	for (const auto& [tag, country]: countries)
	{
		if (!country->getSourceCountry())
			continue;
		if (country->getSubStates().empty())
			continue;
		const auto& eu5Rivals = country->getSourceCountry()->getRivals();
		std::set<std::string> newRivals;
		for (const auto& rival: eu5Rivals)
		{
			if (!isEU5CountryConvertedAndLanded(rival))
				continue;

			const auto& rivalTag = countryMapper->getV3Tag(rival);
			if (*rivalTag == tag)
				continue;
			const auto& rivalCountry = countries.at(*rivalTag);
			if (country->getProcessedData().type == "decentralized" || rivalCountry->getProcessedData().type == "decentralized")
				continue;

			auto& r1 = country->getRelation(*rivalTag);
			auto& r2 = rivalCountry->getRelation(tag);

			r1.increaseRelations(-100);
			r2.increaseRelations(-100);

			// only create an actual rivalry if it's a same-westernization country, or it'll autobreak at game start. Subjects can't
			// keep rivals at all, as they may not start diplomatic plays.
			if (country->getProcessedData().westernized == rivalCountry->getProcessedData().westernized && country->getOverlord().empty() &&
				 rivalCountry->getOverlord().empty())
				newRivals.emplace(*rivalTag);
			++counter;
		}
		country->setRivals(newRivals); // rivals are one-way, but relations suck both ways.
	}
	Log(LogLevel::Info) << "<> Transcribed " << counter << " rivalries.";
}

void V3::PoliticalManager::convertTruces(const date& lastEU5Date)
{
	Log(LogLevel::Info) << "-> Transcribing truces.";
	auto counter = 0;

	for (const auto& [tag, country]: countries)
	{
		if (!country->getSourceCountry())
			continue;
		if (country->getSubStates().empty())
			continue;
		for (const auto& [target, truceEnd]: country->getSourceCountry()->getTruces())
		{
			if (!isEU5CountryConvertedAndLanded(target))
				continue;
			const auto& targetTag = countryMapper->getV3Tag(target);
			if (*targetTag == tag)
				continue;
			if (country->getProcessedData().type == "decentralized" || countries.at(*targetTag)->getProcessedData().type == "decentralized")
				continue;

			const int conversionDateDays = lastEU5Date.getYear() * 365 + lastEU5Date.getMonth() * 30 + lastEU5Date.getDay(); // approximating
			const auto remainingTruceDays = truceEnd.getYear() * 365 + truceEnd.getMonth() * 30 + truceEnd.getDay() - conversionDateDays;
			const auto remainingTruceMonths = static_cast<int>(std::round(static_cast<double>(remainingTruceDays) / 30.417)); // let's .. approximate.
			if (remainingTruceMonths <= 0)
				continue; // The truce ran out before the save's last day.

			country->addTruce(*targetTag, remainingTruceMonths);
			counter++;
		}
	}
	Log(LogLevel::Info) << "<> Transcribed " << counter << " truces.";
}

void V3::PoliticalManager::convertWars(const std::map<long long, std::shared_ptr<EU5::War>>& eu5Wars)
{
	Log(LogLevel::Info) << "-> Transcribing wars.";

	const auto& subjectTypeBySubject = getSubjectTypeBySubject();
	std::set<std::pair<std::string, std::string>> enemies; // primaries of plays so far, in alphabetical order.
	auto headless = 0;
	auto repeated = 0;
	auto unfitting = 0;
	for (const auto& [warID, war]: eu5Wars)
	{
		const auto& initiatorTag = getWarringTag(war->getAttackers().front());
		const auto& targetTag = getWarringTag(war->getDefenders().front());
		if (!initiatorTag || !targetTag || *initiatorTag == *targetTag)
		{
			Log(LogLevel::Debug) << "War " << warID << " (" << war->getName() << ") of " << war->getAttackers().front() << " against "
										<< war->getDefenders().front() << " lost the leader of a side in conversion.";
			++headless;
			continue;
		}
		const auto& enemyPair = std::minmax(*initiatorTag, *targetTag);
		if (enemies.contains(enemyPair))
		{
			Log(LogLevel::Debug) << "War " << warID << " (" << war->getName() << ") is between " << *initiatorTag << " and " << *targetTag
										<< ", who are fighting an earlier war.";
			++repeated;
			continue;
		}
		const auto& play = fitDiplomaticPlay(pickDiplomaticPlay(warID, *war), *countries.at(*initiatorTag), *countries.at(*targetTag), subjectTypeBySubject);
		if (!play)
		{
			Log(LogLevel::Debug) << "War " << warID << " (" << war->getName() << ") has no play " << *initiatorTag << " may start against " << *targetTag << ".";
			++unfitting;
			continue;
		}

		enemies.emplace(enemyPair);
		DiplomaticPlay diplomaticPlay{.initiator = *initiatorTag, .target = *targetTag, .type = *play};
		std::set<std::string> inPlay{*initiatorTag, *targetTag}; // merges can leave someone on both sides.
		enlistBackers(war->getAttackers(), inPlay, diplomaticPlay.initiatorBackers);
		enlistBackers(war->getDefenders(), inPlay, diplomaticPlay.targetBackers);
		diplomaticPlays.emplace_back(diplomaticPlay);
	}

	if (headless)
		Log(LogLevel::Info) << "<> " << headless << " wars lost the leader of a side in conversion. Dropped them.";
	if (repeated)
		Log(LogLevel::Info) << "<> " << repeated << " wars are between countries fighting an earlier war. Dropped them.";
	if (unfitting)
		Log(LogLevel::Info) << "<> " << unfitting << " wars are between a subject and someone it may start no play against. Dropped them.";
	Log(LogLevel::Info) << "<> Transcribed " << diplomaticPlays.size() << " wars.";
}

std::map<std::string, std::string> V3::PoliticalManager::getSubjectTypeBySubject() const
{
	std::map<std::string, std::string> subjectTypeBySubject;
	for (const auto& agreement: agreements)
		if (subjectTypes.contains(agreement.type))
			subjectTypeBySubject.emplace(agreement.second, agreement.type);
	return subjectTypeBySubject;
}

std::optional<std::string> V3::PoliticalManager::getWarringTag(const std::string& eu5Tag) const
{
	if (!isEU5CountryConvertedAndLanded(eu5Tag))
		return std::nullopt;
	const auto& tag = countryMapper->getV3Tag(eu5Tag);
	if (countries.at(*tag)->getProcessedData().type == "decentralized")
		return std::nullopt;
	return tag;
}

std::string V3::PoliticalManager::pickDiplomaticPlay(const long long warID, const EU5::War& war) const
{
	if (war.isRevolt())
		return "dp_revolution";
	if (const auto& play = casusBelliMapper.getDiplomaticPlay(war.getCasusBelli()); play)
		return *play;
	Log(LogLevel::Warning) << "War " << warID << " (" << war.getName() << ") has casus belli " << war.getCasusBelli()
								  << ", which casus_belli_map.txt doesn't know. It will be a " << casusBelliMapper.getFallback() << ".";
	return casusBelliMapper.getFallback();
}

void V3::PoliticalManager::enlistBackers(const std::vector<std::string>& eu5Tags, std::set<std::string>& inPlay, std::vector<std::string>& backers) const
{
	for (const auto& eu5Tag: eu5Tags)
		if (const auto& tag = getWarringTag(eu5Tag); tag && inPlay.emplace(*tag).second)
			backers.emplace_back(*tag);
}

std::optional<std::string> V3::PoliticalManager::fitDiplomaticPlay(const std::string& play,
	 const Country& initiator,
	 const Country& target,
	 const std::map<std::string, std::string>& subjectTypeBySubject) const
{
	const auto initiatorIsTargetsSubject = initiator.getOverlord() == target.getTag();
	const auto targetIsInitiatorsSubject = target.getOverlord() == initiator.getTag();

	// We let every subject fight for its independence.
	if ((play == "dp_independence" && initiatorIsTargetsSubject) || (play == "dp_reduce_autonomy" && targetIsInitiatorsSubject))
		return play;
	// Other plays we use, the fallback among them, rule out a subject and its overlord in their 'possible', and making a subject of one's
	// own subject is no aim.
	if (initiatorIsTargetsSubject || targetIsInitiatorsSubject || !mayStartPlays(initiator, subjectTypeBySubject))
		return std::nullopt;
	return adjustDiplomaticPlay(play, initiator, target);
}

bool V3::PoliticalManager::mayStartPlays(const Country& country, const std::map<std::string, std::string>& subjectTypeBySubject)
{
	const auto& subjectType = subjectTypeBySubject.find(country.getTag());
	return subjectType == subjectTypeBySubject.end() || subjectTypesStartingPlays.contains(subjectType->second);
}

std::string V3::PoliticalManager::adjustDiplomaticPlay(const std::string& play, const Country& initiator, const Country& target) const
{
	if (play == "dp_make_tributary" || play == "dp_make_protectorate")
	{
		if (!target.getOverlord().empty())
			return casusBelliMapper.getFallback();
		// As with subjects in convertDiplomacy: unrecognized overlords have no protectorates, recognized ones no tributaries.
		return initiator.getProcessedData().type == "unrecognized" ? "dp_make_tributary" : "dp_make_protectorate";
	}
	if (play == "dp_independence" || play == "dp_reduce_autonomy")
		return casusBelliMapper.getFallback(); // Not against one's overlord or subject.
	if (play == "dp_conquer_state" && claimsCapital(initiator.getTag(), target))
		return "dp_return_state"; // dp_conquer_state's war goal is invalid on a claimed state, dp_return_state's needs the claim.
	return play;
}

bool V3::PoliticalManager::claimsCapital(const std::string& claimant, const Country& country)
{
	for (const auto& subState: country.getSubStates())
		if (subState->getHomeStateName() == country.getProcessedData().capitalStateName && subState->getHomeState() &&
			 subState->getHomeState()->getClaims().contains(claimant))
			return true;
	return false;
}

void V3::PoliticalManager::expandReleasablesFootprint(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Expanding Releasables footprint.";
	auto counter = 0;

	// For releasables that have cores on >60% state provinces, we want to release entire state, not just the provinces they owned.
	// Only reason for this is cleaner borders.

	for (const auto& country: countries | std::views::values)
	{
		bool expanded = false;
		// releasables own no states but have unowned cores somewhere.
		if (!country->getSubStates().empty() || country->getUnownedCoreSubStates().empty())
			continue;
		std::map<std::string, std::set<std::string>> stateProvinces;
		for (const auto& subState: country->getUnownedCoreSubStates())
		{
			auto stateProvinceIDs = subState->getProvinceIDs();
			stateProvinces[subState->getHomeStateName()].insert(stateProvinceIDs.begin(), stateProvinceIDs.end());
		}

		for (auto& [stateName, provinces]: stateProvinces)
		{
			auto allProvinceIDs = clayManager.getStateProvinceIDs(stateName);
			if (allProvinceIDs.empty())
				continue;
			if (static_cast<double>(provinces.size()) / static_cast<double>(allProvinceIDs.size()) > 0.6)
			{
				provinces = allProvinceIDs;
				expanded = true;
			}
		}
		for (const auto& provinces: stateProvinces | std::views::values)
			country->addUnownedProvinces(provinces);
		if (expanded)
			++counter;
	}
	Log(LogLevel::Info) << "<> Expanded " << counter << " releasables.";
}

void V3::PoliticalManager::alterMajorFormables(const ClayManager& clayManager, const mappers::CultureMapper& cultureMapper)
{
	Log(LogLevel::Info) << "-> Fitting Major Formables to the World.";
	auto counter = 0;
	const auto& cultureDefs = cultureMapper.getV3CultureDefinitions();

	auto formables = majorFormablesLoader.getMajorFormables();
	for (auto& [tag, formable]: formables)
	{
		// The formation's cultures are its country definition's. No definition, nothing to fit.
		if (!formable.isMajor() || !countries.contains(tag))
			continue;
		const auto& country = countries.at(tag);
		const auto vanillaCultures = country->getProcessedData().cultures;

		// Vanilla territory, whichever way it's given.
		std::set<std::string> territory = formable.getStates();
		if (!formable.getGeographicRegion().empty())
			territory = clayManager.getStateNamesForRegion(formable.getGeographicRegion());
		else if (formable.usesCultureStates())
			for (const auto& [stateName, state]: clayManager.getStates())
				if (std::ranges::any_of(state->getHomelands(), [&vanillaCultures](const auto& homeland) {
						 return vanillaCultures.contains(homeland);
					 }))
					territory.emplace(stateName);
		if (territory.empty())
		{
			Log(LogLevel::Warning) << "Major formable " << tag << " has no territory we can make out. Leaving it be.";
			continue;
		}

		// Cultures we made (vanilla ones are in the game already) join if they share a heritage with ours and have a homeland on our land.
		std::set<std::string> heritages;
		for (const auto& culture: vanillaCultures)
			if (cultureDefs.contains(culture) && !cultureDefs.at(culture).heritage.empty())
				heritages.emplace(cultureDefs.at(culture).heritage);
		auto cultures = vanillaCultures;
		for (const auto& [cultureName, cultureDef]: cultureDefs)
		{
			if (cultureDef.skipExport || cultures.contains(cultureName) || !heritages.contains(cultureDef.heritage))
				continue;
			if (std::ranges::any_of(territory, [&clayManager, &cultureName](const auto& stateName) {
					 return clayManager.getStates().contains(stateName) && clayManager.getStates().at(stateName)->getHomelands().contains(cultureName);
				 }))
			{
				cultures.emplace(cultureName);
				formable.addCulture(cultureName);
				country->addCulture(cultureName);
			}
		}

		// Our land is also wherever our cultures are most of the people, in the regions we already span. Homelands alone are too generous
		// (a single German-run substate in Bosnia makes one), and overseas colonies stay out.
		std::set<std::string> regions;
		for (const auto& stateName: territory)
			if (const auto& region = clayManager.getParentRegionName(stateName); region)
				regions.emplace(*region);
		auto newTerritory = territory;
		for (const auto& [stateName, state]: clayManager.getStates())
		{
			if (state->isSea() || state->isLake())
				continue;
			const auto& region = clayManager.getParentRegionName(stateName);
			if (!region || !regions.contains(*region))
				continue;
			double ours = 0;
			double everyone = 0;
			for (const auto& subState: state->getSubStates())
				for (const auto& pop: subState->getSubStatePops().getPops())
				{
					everyone += pop.getSize();
					if (cultures.contains(pop.getCulture()))
						ours += pop.getSize();
				}
			if (everyone > 0 && ours * 2 > everyone)
				newTerritory.emplace(stateName);
		}

		if (formable.getAddedCultures().empty() && newTerritory == territory)
			continue;
		formable.setStates(newTerritory);
		Log(LogLevel::Debug) << "Major formable " << tag << " spans " << territory.size() << " -> " << newTerritory.size() << " states and took in "
									<< formable.getAddedCultures().size() << " cultures.";
		++counter;
	}
	majorFormablesLoader.setFormables(formables);
	Log(LogLevel::Info) << "<> Fitted " << counter << " major formables.";
}

void V3::PoliticalManager::alterReleasablesReligion()
{
	Log(LogLevel::Info) << "-> Altering Releasables state religions.";
	auto counter = 0;

	// Releasables are dead. We look at their core territories, make a census of their primary cultures' religions there,
	// and pick the dominant one.
	for (const auto& country: countries | std::views::values)
	{
		// releasables own no states but have unowned cores somewhere.
		if (!country->getSubStates().empty() || country->getUnownedCoreSubStates().empty())
			continue;

		// the census.
		const auto& stateCultures = country->getProcessedData().cultures;
		std::map<std::string, double> religionCounts;
		for (const auto& subState: country->getUnownedCoreSubStates())
			for (const auto& pop: subState->getSubStatePops().getPops())
				if (stateCultures.contains(pop.getCulture()) && !pop.getReligion().empty())
					religionCounts[pop.getReligion()] += pop.getSize();

		if (religionCounts.empty()) // possible with 0 pops, but bad. Not our problem, this is legitimate under "don't delete dead nations".
			continue;

		const auto& dominantReligion = std::ranges::max_element(religionCounts, {}, [](const auto& religionCount) {
			return religionCount.second;
		})->first;
		if (dominantReligion == country->getProcessedData().religion)
			continue;

		country->setReligion(dominantReligion);
		++counter;
	}
	Log(LogLevel::Info) << "<> Updated religion for " << counter << " releasables.";
}

void V3::PoliticalManager::incorporateStates(const mappers::CultureMapper& cultureMapper, const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Incorporating States.";

	auto incorporated = 0;
	auto unIncorporated = 0;

	for (const auto& country: countries | std::views::values)
	{
		const auto capitalRegionName = clayManager.getParentRegionName(country->getProcessedData().capitalStateName);

		for (const auto& subState: country->getSubStates())
		{
			// If the state is in same region as capital, incorporate.
			if (capitalRegionName && clayManager.getParentRegionName(subState->getHomeStateName()) == capitalRegionName)
			{
				subState->setIncorporated(true);
				++incorporated;
				continue;
			}

			// Otherwise check if any of its homelands are not discriminated. If there's at least some accepted people (via homeland status), incorporate.
			const auto& homeState = subState->getHomeState();
			if (homeState && std::ranges::any_of(homeState->getHomelands(), [&country, &cultureMapper](const auto& culture) {
					 return !country->isCultureDiscriminated(culture, cultureMapper);
				 }))
			{
				subState->setIncorporated(true);
				++incorporated;
			}
			else
			{
				subState->setIncorporated(false);
				++unIncorporated;
			}
		}
	}

	Log(LogLevel::Info) << "<> Incorporated " << incorporated << " states, " << unIncorporated << " are unincorporated.";
}

void V3::PoliticalManager::designateTreatyPorts(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Designating Treaty Ports and Vacating Pops.";

	auto count = 0;

	for (const auto& country: countries | std::views::values)
	{
		const auto capitalRegionName = clayManager.getParentRegionName(country->getProcessedData().capitalStateName);

		for (const auto& subState: country->getSubStates())
		{
			// If the state is in same region as capital, skip!
			if (capitalRegionName && clayManager.getParentRegionName(subState->getHomeStateName()) == capitalRegionName)
				continue;

			// Otherwise check if it's a single-province state and a named port.
			if (subState->getProvinces().size() != 1 || !subState->getHomeState())
				continue;

			if (const auto& theProvince = subState->getProvinces().begin()->second; theProvince && theProvince->isPort())
			{
				subState->setTreatyPort();
				subState->vacateTreatyPortPops();
				++count;
			}
		}
	}

	Log(LogLevel::Info) << "<> Designated " << count << " treaty ports.";
}

void V3::PoliticalManager::distributeColonialClaims(const ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Distributing Colonial Claims.";
	auto colonialCounter = 0;
	auto destinyCounter = 0;

	// sort all states with decentralized nations in them into a registry.
	std::map<std::string, std::vector<std::shared_ptr<SubState>>> colonizableStates;
	// And also all substates in a colonial region regardless of ownership.
	std::map<std::string, std::vector<std::shared_ptr<SubState>>> manifestDestinyRegions;

	for (const auto& [stateName, state]: clayManager.getStates())
	{
		for (const auto& subState: state->getSubStates())
		{
			if (subState->getOwner() && subState->getOwner()->getProcessedData().type == "decentralized")
				colonizableStates[stateName].emplace_back(subState);

			if (const auto& regionName = clayManager.getParentRegionName(subState->getHomeStateName()); regionName)
				manifestDestinyRegions[*regionName].emplace_back(subState);
		}
	}

	// Now, for all countries, that are colonial, if they have a state (presence) in one of these states, claim all the uncolonized substates in the region.
	// Also, for capital location, claim all substates in capital region.

	for (const auto& country: countries | std::views::values)
	{
		if (country->getProcessedData().type != "colonial") // this affects both indeps and deps, no worries.
			continue;

		std::set<std::string> statesToClaim;
		for (const auto& subState: country->getSubStates())
			statesToClaim.emplace(subState->getHomeStateName());

		const auto& capitalRegion = clayManager.getParentRegionName(country->getProcessedData().capitalStateName);

		// now for all subStates in that state, that contain uncolonized clay (in the registry above), file a claim.
		for (const auto& stateName: statesToClaim)
		{
			if (colonizableStates.contains(stateName))
			{
				for (const auto& subState: colonizableStates.at(stateName))
				{
					subState->addClaim(country->getTag());
					++colonialCounter;
				}
			}

			if (const auto& regionName = clayManager.getParentRegionName(stateName);
				 regionName && capitalRegion && *regionName == *capitalRegion && manifestDestinyRegions.contains(*regionName))
			{
				for (const auto& subState: manifestDestinyRegions.at(*regionName))
				{
					subState->addClaim(country->getTag());
					++destinyCounter;
				}
			}
		}
	}

	Log(LogLevel::Info) << "<> Distributed " << colonialCounter << " colonial claims and " << destinyCounter << " manifest destiny claims.";
}

bool V3::PoliticalManager::isValidForColonialReplacement(const std::string& tag) const
{
	// Free, or held by a vanilla-only or generated country, which has nothing of EU5 to lose.
	if (!countries.contains(tag))
		return true;
	if (!countries.at(tag)->getSourceCountry())
		return true;
	return false;
}

void V3::PoliticalManager::changeTag(const std::string& replacement, const std::string& tag)
{
	if (countries.contains(replacement))
		countries[replacement] = countries[tag];
	else
		countries.emplace(replacement, countries.at(tag));
	countries.erase(tag);

	countries[replacement]->setTag(replacement);

	countryMapper->relink(countries.at(replacement)->getSourceCountry()->getTag(), tag, replacement);
}

bool V3::PoliticalManager::isEU5CountryConvertedAndLanded(const std::string& eu5Tag) const
{
	const auto& targetTag = countryMapper->getV3Tag(eu5Tag);
	if (!targetTag)
		return false;
	if (!countries.contains(*targetTag))
		return false;
	const auto& targetCountry = countries.at(*targetTag);
	if (targetCountry->getSubStates().empty())
		return false;
	return true;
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
