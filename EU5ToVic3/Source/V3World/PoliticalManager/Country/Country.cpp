#include "Country.h"
#include "ClayManager/State/SubState.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "Loaders/LawLoader/Law.h"
#include "Loaders/LocLoader/LocalizationLoader.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <ranges>

namespace
{
commonItems::Color generateDecentralizedColors(const std::string& tag)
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
} // namespace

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
	auto sortedSubStates = incorporatedStates;

	// descending order
	auto popComparison = [](const std::shared_ptr<SubState>& lhs, const std::shared_ptr<SubState>& rhs) {
		return lhs->getSubStatePops().getPopCount() > rhs->getSubStatePops().getPopCount();
	};

	std::sort(sortedSubStates.begin(), sortedSubStates.end(), popComparison);

	const int numTopSubStates = std::max(static_cast<int>(static_cast<double>(sortedSubStates.size()) * percentile), 1);

	return std::vector<std::shared_ptr<SubState>>{sortedSubStates.begin(), sortedSubStates.begin() + numTopSubStates};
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
		vanillaData->color = laFabricaDeColor.getColor(theStream);
	});
	registerKeyword("primary_unit_color", [this](std::istream& theStream) {
		vanillaData->primaryUnitColor = laFabricaDeColor.getColor(theStream);
	});
	registerKeyword("secondary_unit_color", [this](std::istream& theStream) {
		vanillaData->secondaryUnitColor = laFabricaDeColor.getColor(theStream);
	});
	registerKeyword("tertiary_unit_color", [this](std::istream& theStream) {
		vanillaData->tertiaryUnitColor = laFabricaDeColor.getColor(theStream);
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
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void V3::Country::generateDecentralizedData(const LocalizationLoader& v3LocLoader)
{
	// COMMON/COUNTRY DATA
	processedData.color = generateDecentralizedColors(tag);
	processedData.tier = "principality";													// this appears to be common for decentralized nations.
	if (!subStates.empty())																		// this really shouldn't be empty.
		processedData.capitalStateName = subStates.front()->getHomeStateName(); // any will do.
	generateDecentralizedLocs(v3LocLoader);
	setDecentralizedEffects();
}

void V3::Country::setDecentralizedEffects()
{
	// COMMON/HISTORY/COUNTRY - for now, let's default everything to tier: bottom regardless of geography.
	processedData.effects.clear();
	processedData.effects.emplace("effect_starting_technology_tier_7_tech"); // tech
	processedData.effects.emplace("effect_starting_politics_traditional");	 // politics
	processedData.effects.emplace("effect_native_conscription_3");				 // conscription
	processedData.laws.clear();
	processedData.laws.emplace("law_debt_slavery"); // slavery
	processedData.populationEffects.clear();
	processedData.populationEffects.emplace("effect_starting_pop_literacy_baseline"); // no literacy
	processedData.populationEffects.emplace("effect_starting_pop_wealth_low");			 // no wealth
}

void V3::Country::generateDecentralizedLocs(const LocalizationLoader& v3LocLoader)
{
	// We're basing the name off culture. Trouble is, culture can be either eu5 or vic3.
	if (processedData.cultures.empty())
		return; // uh-huh.

	const auto& culture = *processedData.cultures.begin();
	if (culture.empty())
		return; // Should never happen, but a blank culture would blow up capitalization below.

	// TODO: EU5 - EU4ToVic3 asked EU4 localizations first. Plug in EU5 localizations once we load them.
	const auto v3Locs = v3LocLoader.getLocForKey(culture, "english");

	if (v3Locs && !v3Locs->empty())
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

	// By default we're copying DECENTRALIZED nations. This means their effects should be set as if they were decentralized.
	// EU4ToVic3 had a VN (Voltaire's Nightmare, an EU4 mod) branch here that imported entire vanilla histories. EU5 has no such thing.
	setDecentralizedEffects();

	// do we have a name waiting for us?
	const auto& tagName = v3LocLoader.getLocMapForKey(tag);
	const auto& tagAdj = v3LocLoader.getLocMapForKey(tag + "_ADJ");
	if (tagName && tagAdj)
	{
		processedData.namesByLanguage = *tagName;
		processedData.adjectivesByLanguage = *tagAdj;
	}
	// TODO: EU5 - EU4ToVic3 checked EU4 localizations here for modded decentralized inputs.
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

double V3::Country::yearCapFactor(const date& targetDate)
{
	/*
		Drop nominal literacy or industry according to starting date. The curve is crafted to hit the following literacy percentage points:
		1836: 1
		1821: 0.85
		1750: 0.5
		1650: 0.3
		1490: 0.2
		1350: 0.15
		It will fail to hit those points exactly but won't err by much.
	*/
	const auto currentYear = std::fmax(targetDate.diffInYears(date("0.1.1")), 0);
	const auto yearFactor = (0.1 + 4'614'700 * currentYear) / (1 + static_cast<double>(103'810'000.0f) * currentYear - 54'029 * pow(currentYear, 2));
	return yearFactor;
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
		return jobBreakdown; // No people, no shares. EU4ToVic3 divided by zero here.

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
