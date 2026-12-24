#include "Country.h"
#include "CharacterManager/EU5Character.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "CountryTierMapper/CountryTierMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "EconomyManager/Building/Building.h"
#include "Loaders/DefinesLoader/PoliticalDefinesLoader.h"
#include "Loaders/DefinesLoader/Vic3DefinesLoader.h"
#include "Loaders/LawLoader/Law.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "PoliticalManager/TechValues/TechValues.h"
#include "PopulationSetupMapper/PopulationSetupMapper.h"
#include "ReligionMapper/ReligionMapper.h"
#include "TechSetupMapper/TechSetupMapper.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <ranges>

namespace
{
// A second (or third) primary culture is rare in Vic3. We grant one only when a culture other than our own makes up at least this share of
// our people. EU5 accepted cultures don't enter into this at all.
constexpr double ADDITIONAL_PRIMARY_CULTURE_SHARE = 0.35;
// ...and only when we're big enough to hold two peoples. A city state or a two-state duchy with a big minority is just that: a country with
// a big minority.
constexpr int MIN_STATES_FOR_ADDITIONAL_PRIMARY_CULTURE = 3;
// Tech deficit is a share of the leader's tech, not a number of techs: EU5 advances weigh as much as their age, so by 1600 the leader
// runs hundreds of points ahead, and France 70 points behind a German bishopric would come out decentralized. The leader is the leading
// pack (see PoliticalManager), not the one bishopric. Up to 20% behind is fully westernized, 50% behind is nothing.
constexpr double FULLY_WESTERNIZED_TECH_DEFICIT = 0.20;
constexpr double UNWESTERNIZED_TECH_DEFICIT = 0.50;
// Missing every institution the leader has costs half of the civLevel.
constexpr double INSTITUTION_DEFICIT_WEIGHT = 50.0;
// Literacy scores in westernization.txt: 5 leaves EU5's literacy alone. Each point below takes 20% of it, each point above adds 10%.
constexpr int NEUTRAL_LITERACY_SCORE = 5;
constexpr double LITERACY_PENALTY_PER_POINT = 0.2;
constexpr double LITERACY_BONUS_PER_POINT = 0.1;

// Every country gets this much bureaucracy for free (base_values in 00_code_static_modifiers.txt). Administration covers the rest.
constexpr double FREE_BUREAUCRACY = 100.0;
// An administration costs paper and clerks many countries can ill afford, vanilla Qing being the worst of it. A bureaucracy deficit
// costs some taxes, a surplus costs money every week and the AI tears it down anyway, so only the westernized are fully covered.
constexpr double UNWESTERNIZED_BUREAUCRACY_COVERAGE = 0.75;
} // namespace

commonItems::Color V3::Country::generateDecentralizedColors(const std::string& tag)
{
	if (tag.size() < 3)
		return commonItems::Color{std::array{15, 86, 112}}; // I just like these numbers.
	// unsigned, or a stray utf8 byte in a modded tag gets us negative colors.
	int r = static_cast<unsigned char>(tag[0]) * 17 % 256; // should be random enough.
	int g = static_cast<unsigned char>(tag[1]) * 43 % 256;
	int b = static_cast<unsigned char>(tag[2]) * 11 % 256;
	if (r < 50) // make them brighter.
		r += 50;
	if (g < 50)
		g += 50;
	if (b < 50)
		b += 50;
	return commonItems::Color{std::array{r, g, b}};
}

void V3::Country::initializeCountry(std::istream& theStream)
{
	registerKeys();
	vanillaData = VanillaCommonCountryData();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::Country::storeVanillaCountryType(std::istream& theStream)
{
	registerVanillaTypeKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

std::vector<std::shared_ptr<V3::SubState>> V3::Country::topPercentileStatesByPop(const double percentile) const
{
	std::vector<std::shared_ptr<SubState>> incorporatedStates;
	for (const auto& state: subStates)
		if (state->isIncorporated())
			incorporatedStates.emplace_back(state);
	if (incorporatedStates.empty())
		return incorporatedStates;

	// Ranks this country's substates by population then returns the top x% of them by population, the largest state will always be returned.
	// descending order
	auto popComparison = [](const std::shared_ptr<SubState>& lhs, const std::shared_ptr<SubState>& rhs) {
		return lhs->getSubStatePops().getPopCount() > rhs->getSubStatePops().getPopCount();
	};

	std::ranges::sort(incorporatedStates, popComparison);

	const int numTopSubStates = std::max(static_cast<int>(static_cast<double>(incorporatedStates.size()) * percentile), 1);

	incorporatedStates.resize(numTopSubStates);

	return incorporatedStates;
}

int V3::Country::getTechInfraCap(const std::map<std::string, Tech>& techMap) const
{
	return std::accumulate(processedData.techs.begin(), processedData.techs.end(), 0, [this, techMap](int sum, const std::string& techName) {
		if (const auto& tech = getTechFromMap(techName, techMap); tech)
		{
			return sum + tech.value().infrastructureMax;
		}
		return sum;
	});
}

double V3::Country::getTechInfraMult(const std::map<std::string, Tech>& techMap) const
{
	return std::accumulate(processedData.techs.begin(), processedData.techs.end(), 0.0, [this, techMap](double sum, const std::string& techName) {
		if (const auto& tech = getTechFromMap(techName, techMap); tech)
		{
			return sum + tech.value().infrastructureMult;
		}
		return sum;
	});
}

int V3::Country::getThroughputMax(const std::map<std::string, Tech>& techMap) const
{
	// 20 is base level Economy of Scale NOT a define.
	return 20 + std::accumulate(processedData.techs.begin(), processedData.techs.end(), 0, [this, techMap](int sum, const std::string& techName) {
		if (const auto& tech = getTechFromMap(techName, techMap); tech)
		{
			return sum + tech.value().throughputMax;
		}
		return sum;
	});
}

bool V3::Country::hasAnyOfTech(const std::set<std::string>& techs) const
{
	if (techs.empty())
	{
		return true;
	}

	return std::ranges::any_of(techs, [this](const std::string& tech) {
		return processedData.techs.contains(tech);
	});
}

bool V3::Country::hasAnyOfLawUnlocking(const std::set<std::string>& laws) const
{
	if (laws.empty())
	{
		return true;
	}

	return std::ranges::any_of(laws, [this](const std::string& targetLaw) {
		return processedData.laws.contains(targetLaw);
	});
}

bool V3::Country::hasAnyOfLawBlocking(const std::set<std::string>& laws) const
{
	if (laws.empty())
	{
		return false;
	}

	return std::ranges::any_of(laws, [this](const std::string& targetLaw) {
		return processedData.laws.contains(targetLaw);
	});
}

int V3::Country::getGovBuildingMax(const std::string& building, const std::map<std::string, Law>& lawsMap, const std::map<std::string, Tech>& techMap) const
{
	const auto tech = std::accumulate(processedData.techs.begin(), processedData.techs.end(), 0, [building, techMap](const int sum, const std::string& tech) {
		if (!techMap.contains(tech))
		{
			Log(LogLevel::Error) << "Couldn't find tech definition for: " << tech;
			return sum;
		}
		if (!techMap.at(tech).maxBuildingLevels.contains(building))
		{
			return sum;
		}

		return sum + techMap.at(tech).maxBuildingLevels.at(building);
	});

	const auto laws = std::accumulate(processedData.laws.begin(), processedData.laws.end(), 0, [building, lawsMap](const int sum, const std::string& law) {
		if (!lawsMap.contains(law))
		{
			Log(LogLevel::Error) << "Couldn't find law definition for: " << law;
			return sum;
		}
		if (!lawsMap.at(law).maxBuildingLevels.contains(building))
		{
			return sum;
		}

		return sum + lawsMap.at(law).maxBuildingLevels.at(building);
	});
	return tech + laws;
}

void V3::Country::loadVanillaColor(std::istream& theStream, std::optional<commonItems::Color>& target, const std::string& colorName) const
{
	try
	{
		target = laFabricaDeColor.getColor(theStream);
	}
	catch (const std::exception& e)
	{
		Log(LogLevel::Warning) << "Country " << tag << " " << colorName << " is broken: " << e.what();
	}
}

void V3::Country::registerKeys()
{
	registerKeyword("dynamic_country_definition", [this](std::istream& theStream) {
		dynamicCountry = true;
		commonItems::ignoreItem("unused", theStream);
	});
	registerKeyword("country_type", [this](std::istream& theStream) {
		vanillaData->type = commonItems::getString(theStream);
	});
	registerKeyword("tier", [this](std::istream& theStream) {
		vanillaData->tier = commonItems::getString(theStream);
	});
	registerKeyword("cultures", [this](std::istream& theStream) {
		for (const auto& culture: commonItems::getStrings(theStream))
			vanillaData->cultures.emplace(culture);
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		vanillaData->religion = commonItems::getString(theStream);
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		vanillaData->capitalStateName = commonItems::getString(theStream);
	});
	registerKeyword("color", [this](std::istream& theStream) {
		loadVanillaColor(theStream, vanillaData->color, "color");
	});
	registerKeyword("primary_unit_color", [this](std::istream& theStream) {
		loadVanillaColor(theStream, vanillaData->primaryUnitColor, "primary unit color");
	});
	registerKeyword("secondary_unit_color", [this](std::istream& theStream) {
		loadVanillaColor(theStream, vanillaData->secondaryUnitColor, "secondary unit color");
	});
	registerKeyword("tertiary_unit_color", [this](std::istream& theStream) {
		loadVanillaColor(theStream, vanillaData->tertiaryUnitColor, "tertiary unit color");
	});
	registerKeyword("is_named_from_capital", [this](const std::string& unused, std::istream& theStream) {
		commonItems::ignoreItem(unused, theStream);
		vanillaData->is_named_from_capital = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void V3::Country::registerVanillaTypeKeys()
{
	registerKeyword("country_type", [this](std::istream& theStream) {
		// Reloading a country we never initialized? Give it a blank slate rather than poking an empty optional.
		if (!vanillaData)
			vanillaData = VanillaCommonCountryData();
		vanillaData->vanillaType = commonItems::getString(theStream);
	});
	registerKeyword("tier", [this](std::istream& theStream) {
		if (!vanillaData)
			vanillaData = VanillaCommonCountryData();
		vanillaData->vanillaTier = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void V3::Country::generateDecentralizedData(const LocalizationLoader& v3LocLoader, const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	// COMMON/COUNTRY DATA
	processedData.color = generateDecentralizedColors(tag);
	processedData.tier = "principality";													// this appears to be common for decentralized nations.
	if (!subStates.empty())																		// this really shouldn't be empty.
		processedData.capitalStateName = subStates.front()->getHomeStateName(); // any will do.
	generateDecentralizedLocs(v3LocLoader, eu5LocLoader);
	setDecentralizedEffects();
}

void V3::Country::generateSecessionNationData(const std::shared_ptr<EU5::Country>& deadNation,
	 const mappers::CountryTierMapper& countryTierMapper,
	 const int stateCount,
	 const std::string& fallbackName,
	 const std::string& fallbackAdjective,
	 const std::optional<commonItems::Color>& fallbackColor)
{
	// Only COMMON/COUNTRY DATA: a nation nobody plays until it rises has no history, laws or techs of its own.
	if (deadNation)
	{
		convertLocalizations(*deadNation);
		processedData.color = deadNation->getColor();
		if (const auto& match = countryTierMapper.matchCountryTier(deadNation->getCountryRank(), stateCount); match)
			processedData.tier = *match;
	}
	if (processedData.namesByLanguage.empty())
	{
		processedData.name = fallbackName;
		processedData.adjective = fallbackAdjective;
		sanitize(processedData.name);
		sanitize(processedData.adjective);
	}
	if (!processedData.color)
		processedData.color = fallbackColor;
	if (!processedData.color)
		processedData.color = generateDecentralizedColors(tag);
	if (processedData.tier.empty())
		processedData.tier = "principality"; // As for EU5 countries without a rank: small and humble is the safe bet.
}

void V3::Country::setDecentralizedEffects()
{
	// COMMON/HISTORY/COUNTRY - for now, let's default everything to tier: bottom regardless of geography.
	processedData.effects.clear();
	processedData.effects.emplace("effect_starting_technology_tier_7_tech"); // tech
	processedData.effects.emplace("effect_starting_politics_traditional");	 // politics
	processedData.effects.emplace("effect_native_conscription_3");				 // conscription
	processedData.laws.clear();
	processedData.laws.emplace("law_debt_slavery");									// slavery
	processedData.literacyEffect = "effect_starting_pop_literacy_baseline"; // no literacy
	processedData.wealthEffect = "effect_starting_pop_wealth_low";				// no wealth
}

void V3::Country::generateDecentralizedLocs(const LocalizationLoader& v3LocLoader, const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	// We're basing the name off culture. Trouble is, culture can be either eu5 or vic3.
	if (processedData.cultures.empty())
		return; // uh-huh.

	const auto& culture = *processedData.cultures.begin();
	if (culture.empty())
		return; // Should never happen, but a blank culture would blow up capitalization below.

	// A culture that came through from EU5 unmapped has its name in EU5's localizations, a Vic3 one in Vic3's.
	const auto eu5Locs = eu5LocLoader.getTextForKey(culture, "english");
	const auto v3Locs = v3LocLoader.getLocForKey(culture, "english");

	if (eu5Locs && !eu5Locs->empty())
		processedData.name = *eu5Locs;
	else if (v3Locs && !v3Locs->empty())
		processedData.name = *v3Locs;
	else
		processedData.name = culture;

	processedData.adjective = processedData.name;
	// capitalize first letter. This is why this has to be english. Unsigned, as utf8 lead bytes are negative chars and toupper hates those.
	processedData.name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(processedData.name[0])));

	// Let's spruce it up.
	const std::vector<std::string> suffixes = {"Territory",
		 "Expanse",
		 "Plains",
		 "Void",
		 "Dominion",
		 "Hegemony",
		 "Tribe",
		 "Horde",
		 "Alliance",
		 "Federation",
		 "Union",
		 "Collective",
		 "Council",
		 "Nation",
		 "Imperium"};

	const auto seed = std::accumulate(culture.begin(), culture.end(), 0, [](int sum, const char& letter) {
		return sum + letter;
	});
	const int selection = std::abs(seed) % static_cast<int>(suffixes.size());
	processedData.name += " " + suffixes[selection];
}

void V3::Country::convertFromEU5Country(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const mappers::IdeaEffectsMapper& ideaEffectMapper,
	 const mappers::CountryTierMapper& countryTierMapper,
	 const bool downTiers)
{
	if (!sourceCountry)
	{
		Log(LogLevel::Warning) << "Converting " << tag << " from EU5 without an EU5 country? Nothing to convert from.";
		return;
	}

	convertColors();
	convertLocalizations(*sourceCountry);

	// Capital goes first. Culture wants to know where we live, in case we're colonists somewhere far away.
	convertCapital(clayManager);
	convertReligion(religionMapper);
	convertCulture(clayManager, cultureMapper, cultureLoader, religionLoader);
	convertTier(countryTierMapper, downTiers);

	// country type is determined after westernization is set.

	// namedaftercapital ? Unsure what to do with this.
	processedData.is_named_from_capital = false;

	// idea effects. EU5 has no ideas, but it has policies, reforms, privileges and societal values, and they're just as telling.
	processedData.ideaEffect = ideaEffectMapper.getEffectForIdeas(sourceCountry->getGovernmentElements());

	// Were we a GP in EU5?
	processedData.wasGP = sourceCountry->isGP();

	// HRE?
	processedData.isHREmember = sourceCountry->isInHRE();
	processedData.isHREmperor = sourceCountry->isHREmperor();

	// slavery - we're setting this law right here and now as it's a base for further laws later when we have techs.
	if (sourceCountry->getLaws().contains("slavery_laws") && sourceCountry->getLaws().at("slavery_laws") == "slavery_outlawed")
		processedData.laws.emplace("law_slavery_banned");

	// (ex-)colonial countries require colonization to continue expanding.
	if (sourceCountry->isColony())
	{
		processedData.laws.emplace("law_colonial_resettlement"); // exploatation is more for africa, imho.
		processedData.techs.emplace("colonization");
		processedData.techs.emplace("international_relations");
		processedData.techs.emplace("tech_bureaucracy");
		processedData.techs.emplace("urbanization");
	}

	// If source was a republic we mush add democracy immediately, or we risk not getting republic law later.
	if (sourceCountry->getGovernmentType() == "republic")
	{
		processedData.techs.emplace("rationalism"); // rationalism is needed for democracy.
		processedData.techs.emplace("democracy");
	}

	// Sericulture can't be researched in Vic3. Vanilla grants it to those who grow silk, and so do we.
	if (sourceCountry->ownsRawMaterial("silk"))
		processedData.techs.emplace("sericulture");
}

void V3::Country::convertColors()
{
	// color - using eu5 colors so people don't lose their shit over red venice and orange england.
	// Strike that. Red Venice FTW.
	// A vanilla tag keeps its vanilla colors (Decentralized World keeps vanilla's colors for the tags it borrows). Only countries Vic3 doesn't
	// know - generated tags and tags without vanilla data - get EU5's.
	// So does a country the player repainted in EU5: that color was a choice.
	if (sourceCountry->hasCustomColor() && sourceCountry->getColor())
		processedData.color = sourceCountry->getColor();
	adoptVanillaColors();
	if (!processedData.color && sourceCountry->getColor())
		processedData.color = sourceCountry->getColor();
	if (!processedData.color)
	{
		// Left without a color the game paints the country black.
		Log(LogLevel::Debug) << "EU5 " << sourceCountry->getTag() << " has no color. Painting " << tag << " ourselves.";
		conversionGaps.colorless = true;
		processedData.color = generateDecentralizedColors(tag);
	}

	// Maybe we're a colonial nation? In that case our colors will be within 1-2 of the overlord. We neeed to fluctuate.
	if (!sourceCountry->getOverlord().empty() && sourceCountry->isColony() && !sourceCountry->hasCustomColor() && processedData.color)
		processedData.color->RandomlyFluctuate(30);
}

void V3::Country::adoptVanillaColors()
{
	if (!processedData.color && vanillaData && vanillaData->color)
		processedData.color = vanillaData->color;
	if (vanillaData && vanillaData->primaryUnitColor)
		processedData.primaryUnitColor = vanillaData->primaryUnitColor;
	if (vanillaData && vanillaData->secondaryUnitColor)
		processedData.secondaryUnitColor = vanillaData->secondaryUnitColor;
	if (vanillaData && vanillaData->tertiaryUnitColor)
		processedData.tertiaryUnitColor = vanillaData->tertiaryUnitColor;
}

void V3::Country::convertLocalizations(const EU5::Country& eu5Country)
{
	// EU5 locs. These came through country_name, so CHI ruled by the Yuan is Yuan, not China. They only reach the output for tags Vic3 has no
	// names for: a vanilla tag goes by its vanilla name.
	processedData.name = eu5Country.getName("english");
	processedData.adjective = eu5Country.getAdjective("english");
	processedData.namesByLanguage = eu5Country.getAllNameLocalizations();
	processedData.adjectivesByLanguage = eu5Country.getAllAdjectiveLocalizations();

	sanitize(processedData.name);
	sanitize(processedData.adjective);
	for (auto& name: processedData.namesByLanguage | std::views::values)
		sanitize(name);
	for (auto& adjective: processedData.adjectivesByLanguage | std::views::values)
		sanitize(adjective);

	if (processedData.namesByLanguage.empty())
	{
		Log(LogLevel::Debug) << "EU5 " << eu5Country.getTag() << " has no name in any language. " << tag << " will go by its tag.";
		conversionGaps.nameless = true;
	}
}

void V3::Country::sanitize(std::string& text)
{
	// A patch for localizations containing "'" - vic3 has an issue parsing those in debug mode, better to replace them with ` to avoid this.
	// Same goes for '"', which would close our quoted strings early.
	std::ranges::replace(text, '\'', '`');
	std::ranges::replace(text, '"', '`');
}

bool V3::Country::ownsState(const std::string& stateName) const
{
	return std::ranges::any_of(subStates, [&stateName](const auto& subState) {
		return subState->getHomeStateName() == stateName;
	});
}

void V3::Country::convertCapital(const ClayManager& clayManager)
{
	for (const auto& subState: subStates)
		if (subState->isCapital())
		{
			processedData.capitalStateName = subState->getHomeStateName();
			return;
		}

	// If that fails (capitals can get lost in transition, dead countries have no substates...), try anything.
	// maybe historical? A capital in someone else's state is no capital, so only if we hold something there - or nothing at all.
	const auto& historicalMatch = clayManager.getHistoricalCapitalState(sourceCountry->getTag());
	if (historicalMatch && (subStates.empty() || ownsState(*historicalMatch)))
	{
		processedData.capitalStateName = *historicalMatch;
		return;
	}

	// still nothing?
	if (!subStates.empty())
	{
		processedData.capitalStateName = subStates[0]->getHomeStateName();
		return;
	}

	// A landless country. It won't exist when the game starts, but its definition still wants a capital, and vanilla's will do.
	// Even a Decentralized World placeholder's: we're not taking anyone's land, just naming a state in a definition.
	if (vanillaData && !vanillaData->capitalStateName.empty())
	{
		processedData.capitalStateName = vanillaData->capitalStateName;
		return;
	}

	// Our cores then. Someone else holds them, but they're the closest thing to home we have.
	if (!unownedCoreSubStates.empty())
	{
		processedData.capitalStateName = unownedCoreSubStates.front()->getHomeStateName();
		return;
	}

	// Nothing yet. Once homelands are known, one of our people's will do.
}

void V3::Country::findCapitalAmongHomelands(const ClayManager& clayManager)
{
	// A landless country with neither a vanilla capital nor cores. Its definition still wants a capital, and its people's homeland is
	// the nearest thing to home it has.
	if (!sourceCountry || !processedData.capitalStateName.empty())
		return;
	for (const auto& culture: processedData.cultures)
		for (const auto& [stateName, state]: clayManager.getStates())
			if (state->getHomelands().contains(culture))
			{
				processedData.capitalStateName = stateName;
				return;
			}
	Log(LogLevel::Warning) << tag << " (EU5 " << sourceCountry->getTag()
								  << ") has neither land, nor a vanilla capital, nor a homeland of its people. Its definition will have no capital.";
}

void V3::Country::convertReligion(const mappers::ReligionMapper& religionMapper)
{
	if (!sourceCountry->getReligion().empty())
	{
		if (const auto& religionMatch = religionMapper.getV3Religion(sourceCountry->getReligion()); religionMatch)
			processedData.religion = *religionMatch;
		else
			Log(LogLevel::Debug) << "EU5 religion " << sourceCountry->getReligion() << " of " << sourceCountry->getTag() << " has no Vic3 match.";
	}
	else
		Log(LogLevel::Debug) << "EU5 " << sourceCountry->getTag() << " had no religion.";

	if (!processedData.religion.empty())
		return;

	// Ask our people what they believe in.
	std::map<std::string, double> religionCensus;
	for (const auto& subState: subStates)
		for (const auto& demographic: subState->getDemographics())
			if (!demographic.religion.empty())
				religionCensus[demographic.religion] += demographic.lowerRatio;
	if (!religionCensus.empty())
	{
		processedData.religion = std::ranges::max_element(religionCensus, [](const auto& a, const auto& b) {
			return a.second < b.second;
		})->first;
		Log(LogLevel::Debug) << tag << " takes the religion of its people: " << processedData.religion << ".";
		conversionGaps.religionFallback = true;
		return;
	}

	if (vanillaData && !vanillaData->religion.empty() && !isVanillaForcedDecentralized())
	{
		processedData.religion = vanillaData->religion;
		Log(LogLevel::Debug) << tag << " takes vanilla religion " << processedData.religion << ".";
		conversionGaps.religionFallback = true;
		return;
	}

	// The game will survive a country without a state religion, it just won't like it.
	Log(LogLevel::Debug) << "Could not determine religion for country: " << tag;
	conversionGaps.religionless = true;
}

void V3::Country::convertCulture(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader)
{
	// Cultures can be tricky. We may have neocultures generated for our pops, meaning we need to account for being a neoculture country.
	// We also can easily have a primary culture with 0 actual pops in our country.
	// EU5's accepted cultures are ignored completely.

	convertPrimaryCulture(clayManager, cultureMapper, cultureLoader, religionLoader);

	// Our people may disagree. A culture that's a big chunk of everyone living here is a primary culture too, whatever EU5 thought of it.
	const auto census = getCensus();
	addCensusCultures(census);

	if (!processedData.cultures.empty())
		return;

	// No primary culture? Our people will tell us who we are.
	if (!census.empty())
	{
		const auto& dominant = std::ranges::max_element(census, [](const auto& a, const auto& b) {
			return a.second < b.second;
		})->first;
		processedData.cultures.emplace(dominant);
		Log(LogLevel::Debug) << tag << " takes the culture of its people: " << dominant << ".";
		conversionGaps.cultureFallback = true;
		return;
	}

	if (vanillaData && !vanillaData->cultures.empty() && !isVanillaForcedDecentralized())
	{
		processedData.cultures = vanillaData->cultures;
		Log(LogLevel::Debug) << tag << " takes vanilla cultures.";
		conversionGaps.cultureFallback = true;
		return;
	}

	// if this fails... do nothing for now. Output will have to cope.
	Log(LogLevel::Debug) << "Could not determine culture for country: " << tag;
	conversionGaps.cultureless = true;
}

void V3::Country::convertPrimaryCulture(const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader)
{
	if (sourceCountry->getPrimaryCulture().empty())
		Log(LogLevel::Debug) << "EU5 " << sourceCountry->getTag() << " had no primary culture.";
	else if (processedData.capitalStateName.empty())
	{
		// We already resurrected dead capitals... Default.
		// TODO: Try to figure out where's a majority of cores? Maybe?
		const auto& cultureMatch = cultureMapper.cultureMatch(clayManager,
			 cultureLoader,
			 religionLoader,
			 sourceCountry->getPrimaryCulture(),
			 sourceCountry->getReligion(),
			 "",
			 tag,
			 false,
			 false);
		if (cultureMatch)
			processedData.cultures.emplace(*cultureMatch);
		else
			Log(LogLevel::Debug) << "Could not set primary culture for " << tag << ".";
	}
	else
	{
		// We have a capital. This is good. Is by any chance the capital in some colonial region, where the eu5 primary culture is an invasive
		// species? We leave such questions to the cultureMapper.
		const auto& cultureMatch = cultureMapper.suspiciousCultureMatch(clayManager,
			 cultureLoader,
			 religionLoader,
			 sourceCountry->getPrimaryCulture(),
			 sourceCountry->getReligion(),
			 processedData.capitalStateName,
			 tag);
		if (cultureMatch)
			processedData.cultures.emplace(*cultureMatch);
	}
}

void V3::Country::addCensusCultures(const std::map<std::string, double>& census)
{
	const auto totalPeople = std::accumulate(census.begin(), census.end(), 0.0, [](double sum, const auto& entry) {
		return sum + entry.second;
	});
	std::set<std::string> states;
	for (const auto& subState: subStates)
		if (const auto& stateName = subState->getHomeStateName(); !stateName.empty())
			states.emplace(stateName);
	if (!processedData.cultures.empty() && totalPeople > 0 && static_cast<int>(states.size()) >= MIN_STATES_FOR_ADDITIONAL_PRIMARY_CULTURE)
		for (const auto& [culture, people]: census)
			if (!processedData.cultures.contains(culture) && people / totalPeople >= ADDITIONAL_PRIMARY_CULTURE_SHARE)
				processedData.cultures.emplace(culture);
}

bool V3::Country::isVanillaEmpire() const
{
	if (!vanillaData)
		return false;
	// Decentralized World makes tribal principalities out of the likes of France and China, so ask vanilla first.
	const auto& tier = vanillaData->vanillaTier.empty() ? vanillaData->tier : vanillaData->vanillaTier;
	return tier == "empire" || tier == "hegemony";
}

void V3::Country::convertTier(const mappers::CountryTierMapper& countryTierMapper, const bool downTiers)
{
	auto rank = sourceCountry->getCountryRank();
	// Downtiering: an empire steps down to a kingdom so it can form something, unless it's an empire in Vic3 as well.
	if (downTiers && rank == "rank_empire" && !isVanillaEmpire())
		rank = "rank_kingdom";
	if (const auto& match = countryTierMapper.matchCountryTier(rank, static_cast<int>(subStates.size()), countProvinces()); match)
	{
		processedData.tier = *match;
		return;
	}

	// Over a third of EU5 countries carry no rank whatsoever. Small and humble is the safe bet.
	processedData.tier = "principality";
	if (!rank.empty())
		Log(LogLevel::Warning) << "No match for country rank " << rank << " (size " << subStates.size() << ") in country_tiers.txt! " << tag
									  << " will be a principality.";
}

std::optional<int> V3::Country::countProvinces() const
{
	auto provinces = 0;
	for (const auto& subState: subStates)
		provinces += static_cast<int>(subState->getProvinces().size());
	if (provinces == 0) // no land, nothing to measure.
		return std::nullopt;
	return provinces;
}

bool V3::Country::isVanillaForcedDecentralized() const
{
	if (!vanillaData)
		return false;
	return vanillaData->type == "decentralized" && !vanillaData->vanillaType.empty() && vanillaData->vanillaType != "decentralized";
}

std::map<std::string, double> V3::Country::getCensus() const
{
	std::map<std::string, double> census;
	for (const auto& subState: subStates)
		for (const auto& demographic: subState->getDemographics())
			if (!demographic.culture.empty())
				census[demographic.culture] += demographic.lowerRatio; // EU5 sizes, see SubState::convertDemographics.
	return census;
}

void V3::Country::copyVanillaData(const LocalizationLoader& v3LocLoader)
{
	// this is done when conversion from eu5 source is impossible - likely because this country doesn't exist in eu5.
	if (!vanillaData)
		return;

	processedData.color = vanillaData->color;
	processedData.type = vanillaData->type;
	processedData.tier = vanillaData->tier;
	processedData.cultures = vanillaData->cultures;
	processedData.religion = vanillaData->religion;
	processedData.capitalStateName = vanillaData->capitalStateName;
	processedData.is_named_from_capital = vanillaData->is_named_from_capital;

	// Vanilla's capital may well have gone to an EU5 country while we kept the rest. A capital we don't own is no capital at all.
	if (!subStates.empty() && std::ranges::none_of(subStates, [this](const auto& subState) {
			 return subState->getHomeStateName() == processedData.capitalStateName;
		 }))
	{
		processedData.capitalStateName = subStates.front()->getHomeStateName();
		processedData.is_named_from_capital = false; // and we're not naming ourselves after someone else's city.
	}

	// By default we're copying DECENTRALIZED nations. This means their effects should be set as if they were decentralized.
	setDecentralizedEffects();

	// do we have a name waiting for us?
	const auto& tagName = v3LocLoader.getLocMapForKey(tag);
	const auto& tagAdj = v3LocLoader.getLocMapForKey(tag + "_ADJ");
	if (tagName && tagAdj)
	{
		processedData.namesByLanguage = *tagName;
		processedData.adjectivesByLanguage = *tagAdj;
	}
}

std::string V3::Country::getName(const std::string& language) const
{
	if (processedData.namesByLanguage.contains(language))
		return processedData.namesByLanguage.at(language);

	// if we're lacking a specific language, try with english.
	if (processedData.namesByLanguage.contains("english"))
		return processedData.namesByLanguage.at("english");

	// custom name?
	if (!processedData.name.empty())
		return processedData.name;

	// otherwise, eh.
	return tag;
}

std::string V3::Country::getAdjective(const std::string& language) const
{
	if (processedData.adjectivesByLanguage.contains(language))
		return processedData.adjectivesByLanguage.at(language);

	// if we're lacking a specific language, try with english.
	if (processedData.adjectivesByLanguage.contains("english"))
		return processedData.adjectivesByLanguage.at("english");

	// custom adj?
	if (!processedData.adjective.empty())
		return processedData.adjective;

	// No adjective anywhere, but a name: "Chunsa" reads better than "M48_ADJ".
	if (auto name = getName(language); name != tag)
		return name;

	// wing it.
	return tag + "_ADJ";
}

double V3::Country::getTotalDev() const
{
	return std::accumulate(subStates.begin(), subStates.end(), 0.0, [](double sum, const auto& substate) {
		return sum + substate->getTotalDev();
	});
}

std::optional<V3::Tech> V3::Country::getTechFromMap(const std::string& techName, const std::map<std::string, Tech>& techMap) const
{
	if (!techMap.contains(techName))
	{
		Log(LogLevel::Error) << tag << "'s technology: " << techName << ", is not a recognized technology.";
		return std::nullopt;
	}
	return techMap.at(techName);
}

void V3::Country::determineSocialHierarchy(const mappers::CultureMapper& cultureMapper)
{
	// Vic3 1.15 social hierarchies come with their own law groups (caste hegemony, edo social system). Vanilla gives the caste system to
	// India and the edo system to Japan. Their pop criteria say who they're really about: hindu South Asians, and Japanese and Ryukyuans.
	// A country gets one when its state religion and a primary culture fit.
	processedData.socialHierarchy.clear();
	for (const auto& culture: processedData.cultures)
	{
		if (processedData.religion == "hindu" && cultureMapper.isCultureInHeritageGroup(culture, "heritage_group_south_asian"))
		{
			processedData.socialHierarchy = "british_indian_caste_system";
			return;
		}
		if (culture == "japanese" || culture == "ryukyuan")
		{
			processedData.socialHierarchy = "edo_system";
			return;
		}
	}
}

bool V3::Country::isCoastal() const
{
	return std::ranges::any_of(subStates, [](const auto& subState) {
		return subState->isCoastal();
	});
}

bool V3::Country::isCultureDiscriminated(const std::string& culture, const mappers::CultureMapper& cultureMapper) const
{
	// Primary cultures are never discriminated, the rest depend on the citizenship law.
	if (processedData.cultures.contains(culture))
		return false;

	const auto sharesHeritage = [&cultureMapper, &culture](const std::string& primaryCulture) {
		return cultureMapper.doCulturesShareHeritage(primaryCulture, culture).value_or(false);
	};
	const auto sharesLanguage = [&cultureMapper, &culture](const std::string& primaryCulture) {
		return cultureMapper.doCulturesShareLanguage(primaryCulture, culture).value_or(false);
	};

	switch (processedData.discriminationLevel)
	{
		case ProcessedData::DISCRIMINATION_LEVEL::National_Supremacy:
			return std::ranges::none_of(processedData.cultures, [&](const auto& primaryCulture) {
				return sharesHeritage(primaryCulture) && sharesLanguage(primaryCulture);
			});
		case ProcessedData::DISCRIMINATION_LEVEL::Racial_Segregation:
			return std::ranges::none_of(processedData.cultures, sharesHeritage);
		case ProcessedData::DISCRIMINATION_LEVEL::Cultural_Exclusion:
			return std::ranges::none_of(processedData.cultures, [&](const auto& primaryCulture) {
				return sharesHeritage(primaryCulture) || sharesLanguage(primaryCulture);
			});
		case ProcessedData::DISCRIMINATION_LEVEL::Multicultural:
			return false;
		default: // Ethnostate, and anyone whose law we don't know.
			return true;
	}
}

void V3::Country::convertCharacters(const mappers::CharacterTraitMapper& characterTraitMapper,
	 const float ageShift,
	 const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const EU5::EU5LocalizationLoader& eu5LocLoader,
	 const date& conversionDate)
{
	if (!sourceCountry)
		return;

	// EU5 tells us who rules, who comes next, and who is married to whom. Dead people stay dead.
	const auto& eu5Ruler = sourceCountry->getRuler();
	const auto& eu5Heir = sourceCountry->getHeir();
	const auto& eu5Consort = sourceCountry->getConsort();
	const auto married = eu5Consort && !eu5Consort->isDead();

	const auto makeCharacter = [&](const EU5::Character& eu5Character, const bool asCommander = false) {
		return Character(eu5Character,
			 characterTraitMapper,
			 ageShift,
			 clayManager,
			 cultureMapper,
			 religionMapper,
			 cultureLoader,
			 religionLoader,
			 eu5LocLoader,
			 processedData.capitalStateName,
			 tag,
			 conversionDate,
			 asCommander);
	};

	// PU fix - having same fellow in a PU leads to a CTD, so junior partners go without their (shared) ruler.
	if (eu5Ruler && !eu5Ruler->isDead() && !deleteRuler)
	{
		auto character = makeCharacter(*eu5Ruler);
		character.ruler = true;
		character.married = married;
		if (processedData.ideaEffect.strongestInterestGroup)
			character.interestGroup = *processedData.ideaEffect.strongestInterestGroup;
		processedData.characters.emplace_back(character);
	}
	if (eu5Heir && !eu5Heir->isDead() && (!eu5Ruler || eu5Heir->getID() != eu5Ruler->getID()))
	{
		auto character = makeCharacter(*eu5Heir);
		character.heir = true;
		processedData.characters.emplace_back(character);
	}

	// Generals, admirals and explorers. EU5 tells us who holds the post today.
	for (const auto& eu5Commander: sourceCountry->getCommanders())
		processedData.characters.emplace_back(makeCharacter(*eu5Commander, true));
}

void V3::Country::electRuler(const PoliticalDefinesLoader& politicalDefines)
{
	// Vic3 checks at start whom the ruler may lead (political_defines.txt): an elected president leads their group, a parliament seats
	// the leader of its strongest governing group, which we can't foresee, and everyone else's ruler leads nobody. Under a parliament
	// our ruler leads a governing group and stands for election.
	const auto& laws = processedData.laws;
	const auto hasAny = [](const std::set<std::string>& have, const std::set<std::string>& wanted) {
		return std::ranges::any_of(wanted, [&have](const std::string& item) {
			return have.contains(item);
		});
	};
	const auto presidential = laws.contains("law_presidential_republic") || laws.contains("law_single_party_state");
	const auto parliamentary = !presidential && laws.contains("law_parliamentary_republic");
	const auto franchise = hasAny(laws, politicalDefines.getFranchiseLaws());
	const auto electingCulture = hasAny(processedData.cultures, politicalDefines.getElectingParliamentCultures());

	for (auto& character: processedData.characters)
	{
		if (!character.ruler)
			continue;
		if (presidential && franchise)
			character.igLeader = !character.interestGroup.empty();
		else if (parliamentary && (franchise || electingCulture))
		{
			character.igLeader = !character.interestGroup.empty();
			character.ruler = false;
		}
	}
}

V3::Relation& V3::Country::getRelation(const std::string& target)
{
	const auto& relation = processedData.relations.find(target);
	if (relation != processedData.relations.end())
		return relation->second;
	Relation newRelation(target);
	processedData.relations.emplace(target, newRelation);
	const auto& newRelRef = processedData.relations.find(target);
	return newRelRef->second;
}

void V3::Country::leaveIsolationism()
{
	if (processedData.laws.contains("law_isolationism"))
	{
		processedData.laws.erase("law_isolationism");
		processedData.laws.emplace("law_mercantilism");
		processedData.techs.emplace("international_trade");
		processedData.techs.emplace("tech_bureaucracy");
		processedData.techs.emplace("urbanization");
	}
}

double V3::Country::getTotalTechs() const
{
	if (!sourceCountry)
		return 0;
	const auto advances = sourceCountry->getAdmTech() + sourceCountry->getDipTech() + sourceCountry->getMilTech();
	return advances / ADVANCES_PER_TECH + processedData.ideaEffect.getTechMod();
}

void V3::Country::determineWesternizationWealthAndLiteracy(const double topTech,
	 const double topInstitutions,
	 const mappers::CultureMapper& cultureMapper,
	 const Configuration::EUROCENTRISM eurocentrism,
	 const mappers::PopulationSetupMapper& populationSetupMapper,
	 const double worldDevelopment)
{
	if (!sourceCountry)
		return; // don't do non-imports.

	calculateBaseLiteracy();
	calculateWesternization(topTech, topInstitutions, cultureMapper, eurocentrism);
	adjustLiteracy(cultureMapper, eurocentrism);
	applyLiteracyAndWealthEffects(populationSetupMapper, worldDevelopment);
	determineCountryType();
}

void V3::Country::determineCountryType()
{
	// Colonies should always be colonial, as it affects triggers. So should dominions, which the game only allows for colonial countries.
	if (sourceCountry->isColony() || sourceCountry->getSubjectType() == "dominion")
	{
		processedData.type = "colonial";
	}
	else if (!processedData.westernized)
	{
		// 20 is the cutoff so american natives that heavily invest into tech
		// end up with more than 20 civLevel score and remain unrecognized.
		// Only tribes go decentralized, and so does whatever has no government (modded, broken). A monarchy, republic, theocracy or horde
		// with poor tech is still a state, and Vic3 has those as unrecognized (Kazakh hordes, Bukhara). A Kongo protestant monarchy holding
		// Venice would come out a chiefdom.
		// Landless tribes only enter the game if someone releases them, and then they are countries. Of vanilla's 394 releasables one is
		// decentralized.
		const auto& government = sourceCountry->getGovernmentType();
		if (processedData.civLevel <= 20 && !subStates.empty() && (government.empty() || government == "tribe"))
		{
			processedData.type = "decentralized";
			setDecentralizedEffects();
		}
		else
			processedData.type = "unrecognized";
	}
	else
	{
		processedData.type = "recognized";
	}
}

void V3::Country::calculateWesternization(const double topTech,
	 const double topInstitutions,
	 const mappers::CultureMapper& cultureMapper,
	 const Configuration::EUROCENTRISM eurocentrism)
{
	// This is base calc, from EU5 advances. Even western countries in severe tech deficit will have a lower civLevel score.
	// Tech deficit is a share of the leader's tech, see FULLY_WESTERNIZED_TECH_DEFICIT. Nobody knowing anything means everybody's equal.
	const auto techDeficit = topTech > 0 ? (topTech - getTotalTechs()) / topTech : 0.0;
	processedData.civLevel = (UNWESTERNIZED_TECH_DEFICIT - techDeficit) / (UNWESTERNIZED_TECH_DEFICIT - FULLY_WESTERNIZED_TECH_DEFICIT) * 100;
	if (topInstitutions > 0)
		processedData.civLevel -= (topInstitutions - static_cast<double>(sourceCountry->getInstitutions().size())) / topInstitutions * INSTITUTION_DEFICIT_WEIGHT;

	// If we're eurocentric, western cultures are westernized whatever their tech, and for everyone else the culture's score is a ceiling.
	if (eurocentrism == Configuration::EUROCENTRISM::EuroCentric)
	{
		if (processedData.cultures.empty())
			Log(LogLevel::Warning) << "Trying to determine westernization of " << tag << " with no cultures!";
		else
		{
			const auto eurociv = cultureMapper.getWesternizationScoreForCulture(*processedData.cultures.begin());
			if (eurociv == 10)
				processedData.civLevel = 100;
			else
				processedData.civLevel = std::min(processedData.civLevel, eurociv * 10.0);
			processedData.industryFactor = cultureMapper.getIndustryScoreForCulture(*processedData.cultures.begin()) / 5.0; // ranges 0.0-2.0
		}
	}

	processedData.civLevel = std::max(processedData.civLevel, 0.0);
	if (processedData.civLevel >= 100)
	{
		processedData.civLevel = 100;
		processedData.westernized = true;
	}
}

void V3::Country::calculateBaseLiteracy()
{
	// EU5 pops are literate or not, so we just ask them, and add (or take away) whatever our idea effects say.
	processedData.literacy = sourceCountry->getLiteracy() / 100.0 + static_cast<double>(processedData.ideaEffect.literacy) / 100.0;
	processedData.literacy = std::clamp(processedData.literacy, 0.0, 1.0);
}

void V3::Country::adjustLiteracy(const mappers::CultureMapper& cultureMapper, const Configuration::EUROCENTRISM eurocentrism)
{
	// EU5's literacy is that of its date and its people already, so it needs no cap by date or civLevel. All we do is the eurocentric
	// cultural mod.
	if (eurocentrism == Configuration::EUROCENTRISM::EuroCentric && !processedData.cultures.empty())
	{
		const auto points = cultureMapper.getLiteracyScoreForCulture(*processedData.cultures.begin()) - NEUTRAL_LITERACY_SCORE;
		processedData.literacy *= 1 + points * (points < 0 ? LITERACY_PENALTY_PER_POINT : LITERACY_BONUS_PER_POINT);
	}
	processedData.literacy = std::clamp(processedData.literacy, 0.0, 1.0);
}

void V3::Country::applyLiteracyAndWealthEffects(const mappers::PopulationSetupMapper& populationSetupMapper, const double worldDevelopment)
{
	auto literacyEffect = populationSetupMapper.getLiteracyEffectForLiteracy(processedData.literacy);
	if (literacyEffect.empty())
		Log(LogLevel::Warning) << "Literacy effect for " << tag << " is empty! Something's wrong!";
	else
		processedData.literacyEffect = literacyEffect;

	// Development grows over the centuries, so being rich means being ahead of the world, not reaching some number.
	const auto relativeDevelopment = worldDevelopment > 0 ? sourceCountry->getAverageDevelopment() / worldDevelopment : 0.0;
	auto wealthEffect = populationSetupMapper.getWealthEffectForDevelopment(relativeDevelopment);
	if (wealthEffect.empty())
		Log(LogLevel::Warning) << "Wealth effect for " << tag << " is empty! Something's wrong!";
	else
		processedData.wealthEffect = wealthEffect;
}

void V3::Country::setTechs(const mappers::TechSetupMapper& techSetupMapper, const double productionScore, const double militaryScore, const double societyScore)
{
	auto productionTechs = techSetupMapper.getTechsForScoreTrack("production", productionScore);
	auto militaryTechs = techSetupMapper.getTechsForScoreTrack("military", militaryScore);
	auto societyTechs = techSetupMapper.getTechsForScoreTrack("society", societyScore);

	processedData.techs.insert(productionTechs.begin(), productionTechs.end());
	processedData.techs.insert(militaryTechs.begin(), militaryTechs.end());
	processedData.techs.insert(societyTechs.begin(), societyTechs.end());
}

int V3::Country::getPopCount() const
{
	return getPopCount(subStates);
}

int V3::Country::getIncorporatedPopCount() const
{
	std::vector<std::shared_ptr<SubState>> incorporatedSubStates;
	for (const auto& subState: subStates)
		if (subState->isIncorporated())
			incorporatedSubStates.emplace_back(subState);
	return getPopCount(incorporatedSubStates);
}

int V3::Country::getPopCount(const std::vector<std::shared_ptr<SubState>>& theSubStates)
{
	return std::accumulate(theSubStates.begin(), theSubStates.end(), 0, [](int sum, const auto& substate) {
		return sum + substate->getSubStatePops().getPopCount();
	});
}

// Returns the percentage breakdown of cultures
std::map<std::string, double> V3::Country::getCultureBreakdown() const
{
	int total = 0;
	std::map<std::string, double> cultureData;
	for (const auto& subState: subStates)
	{
		for (const auto& [culture, amount]: subState->getSubStatePops().getCultureCounts())
		{
			cultureData[culture] += amount;
			total += amount;
		}
	}

	total = total == 0 ? 1 : total;
	for (auto& amount: cultureData | std::views::values)
	{
		amount /= total;
	}
	return cultureData;
}

// Returns a map of each job as a percentage of all jobs in the market.
std::map<std::string, double> V3::Country::getJobBreakdown() const
{
	std::map<std::string, double> jobBreakdown;

	for (const auto& subState: subStates)
	{
		for (const auto& [job, amount]: subState->getEstimatedJobs())
		{
			jobBreakdown[job] += amount;
		}
	}

	const auto popCount = getPopCount();
	if (popCount == 0)
		return jobBreakdown; // No people, no shares.

	for (auto [job, amount]: jobBreakdown)
	{
		jobBreakdown[job] = amount / popCount;
	}

	return jobBreakdown;
}

int V3::Country::getVanillaPopCount() const
{
	return std::accumulate(subStates.begin(), subStates.end(), 0, [](int sum, const auto& substate) {
		return sum + substate->getVanillaPopCount();
	});
}

double V3::Country::calculateBureaucracyTarget(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const
{
	const auto target = std::max(0.0, calculateBureaucracyUsage(lawsMap, defines) - FREE_BUREAUCRACY);
	if (processedData.westernized)
		return target;
	return target * UNWESTERNIZED_BUREAUCRACY_COVERAGE;
}

double V3::Country::calculateBureaucracyUsage(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const
{
	double usage = 0.0;

	usage += calcSubStateBureaucracy(lawsMap, defines);
	usage += calcInstitutionBureaucracy(defines);
	usage += calcCharacterBureaucracy();

	return usage;
}

double V3::Country::calcSubStateBureaucracy(const std::map<std::string, Law>& lawsMap, const Vic3DefinesLoader& defines) const
{
	double lawsMult = 0;
	for (const auto& law: processedData.laws)
	{
		if (!lawsMap.contains(law))
		{
			Log(LogLevel::Warning) << "Finding bureaucracy multiplier of law: " << law << " that has no definition! Skipping.";
			continue;
		}

		lawsMult += lawsMap.at(law).bureaucracyCostMult;
	}
	lawsMult = std::max(lawsMult + 1.0, 0.0);

	double usage = 0;
	for (const auto& subState: subStates)
	{
		// All States - 1 per level of state owned industry (excluding barracks, universities, etc.)
		for (const auto& building: subState->getBuildings())
			for (const auto& owner: building->getShareholders())
				if (owner.type == "national")
					usage += owner.level;

		if (!subState->isIncorporated())
			continue;

		// Incorporated States - STATE_BUREAUCRACY_BASE_COST per incorporated state
		usage += defines.getStateBureaucracyBaseCost();

		// Pops - only pops in incorporated states count
		// Divisor = STATE_BUREAUCRACY_POP_MULTIPLE / STATE_BUREAUCRACY_POP_BASE_COST
		// Modified by laws - game caps this at 0
		if (defines.getStateBureaucracyPopMultiple() > 0 && defines.getStateBureaucracyPopBaseCost() > 0)
			usage += subState->getSubStatePops().getPopCount() / (defines.getStateBureaucracyPopMultiple() / defines.getStateBureaucracyPopBaseCost()) * lawsMult;
	}
	return usage;
}

double V3::Country::calcInstitutionBureaucracy(const Vic3DefinesLoader& defines) const
{
	if (defines.getStateBureaucracyPopMultiple() <= 0)
		return 0;

	double usage = 0;
	double cost = getIncorporatedPopCount() / defines.getStateBureaucracyPopMultiple();
	cost = std::max(cost, defines.getMinimumInvestmentCost());

	for (const auto& level: processedData.institutions | std::views::values)
		usage += cost * level;

	return usage;
}

double V3::Country::calcCharacterBureaucracy() const
{
	double usage = 0;

	for (const auto& character: processedData.characters)
	{
		if (!character.admiral && !character.general)
			continue;

		// Defaulted commanders & rulers
		if (character.commanderRank.empty() || character.commanderRank.find("ruler") != std::string::npos)
		{
			usage += 10;
			continue;
		}

		// Commanders with ranks 1->5
		try
		{
			const int rank = std::stoi(character.commanderRank.substr(character.commanderRank.length() - 1));
			usage += 5 * (rank + 1);
		}
		catch (std::exception& e)
		{
			Log(LogLevel::Error) << "Broken military leader rank: " << character.commanderRank << " - " << e.what();
		}
	}

	return usage;
}

void V3::Country::distributeGovAdmins(const double target, const int PMGeneration, const std::map<std::string, Tech>& techMap, const Building& blueprint) const
{
	if (target <= 0 || PMGeneration <= 0)
		return;
	const auto topSubstates = topPercentileStatesByPop(0.3);
	if (topSubstates.empty())
		return;
	const auto topPop = getPopCount(topSubstates);
	if (topPop <= 0)
		return;

	// Pass out buildings by pop proportion of this subset of States. Generate production targets and account for throughput bonuses.
	// We round down: a sliver of missing bureaucracy is a nuisance, a surplus is money burned every week from day one.
	const int throughputMax = getThroughputMax(techMap);
	std::map<std::shared_ptr<SubState>, std::shared_ptr<Building>> govAdmins;
	double generated = 0;
	for (const auto& substate: topSubstates)
	{
		const double popProportion = static_cast<double>(substate->getSubStatePops().getPopCount()) / topPop;
		const double stateTarget = target * popProportion;

		// Calc levels for generation
		const double scaledLevels = (-1 + std::sqrt(1 + 0.04 * stateTarget / PMGeneration)) * 50;
		int levels = static_cast<int>(std::floor(scaledLevels));
		double bonus = 1 + 0.01 * levels;
		if (scaledLevels > throughputMax)
		{
			bonus = 1 + 0.01 * throughputMax; // Max 20% (base) scaling bonus from levels.
			levels = static_cast<int>(stateTarget / (PMGeneration * bonus));
		}

		// No more clerks than the substate can spare.
		if (blueprint.getWorkersPerLevel() > 0)
			levels = std::min(levels, static_cast<int>(substate->getAvailableWorkforce() / blueprint.getWorkersPerLevel()));
		if (levels <= 0)
			continue;

		const auto govAdmin = std::make_shared<Building>(blueprint);
		govAdmin->setLevel(levels);
		substate->addBuilding(govAdmin);
		substate->addEmployment(levels * blueprint.getWorkersPerLevel());
		govAdmins.emplace(substate, govAdmin);

		generated += levels * PMGeneration * bonus;
	}

	distributeGovAdminRemainders(target, PMGeneration, topSubstates, blueprint, govAdmins, generated);
}

void V3::Country::distributeGovAdminRemainders(const double target,
	 const int PMGeneration,
	 const std::vector<std::shared_ptr<SubState>>& topSubstates,
	 const Building& blueprint,
	 std::map<std::shared_ptr<SubState>, std::shared_ptr<Building>>& govAdmins,
	 double generated)
{
	// Handing out remainders, should be less than # of topSubstates. Only while a whole level still fits under the target.
	// Treating throughput bonuses as negligible here
	for (const auto& substate: topSubstates)
	{
		if (generated + PMGeneration > target)
			break;
		if (substate->getAvailableWorkforce() < blueprint.getWorkersPerLevel())
			continue;

		if (const auto& govAdmin = govAdmins.find(substate); govAdmin != govAdmins.end())
		{
			govAdmin->second->setLevel(govAdmin->second->getLevel() + 1);
		}
		else
		{
			const auto newAdmin = std::make_shared<Building>(blueprint);
			newAdmin->setLevel(1);
			substate->addBuilding(newAdmin);
			govAdmins.emplace(substate, newAdmin);
		}
		substate->addEmployment(blueprint.getWorkersPerLevel());
		generated += PMGeneration;
	}
}
