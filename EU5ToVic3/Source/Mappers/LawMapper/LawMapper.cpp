#include "LawMapper.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "LawGroup.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include <algorithm>
#include <ranges>

namespace
{
std::vector<std::string> sortLaws(const std::map<std::string, std::pair<double, double>>& theMap)
{
	std::vector<std::string> sorted;

	std::vector<std::pair<std::string, std::pair<double, double>>> pairs;
	for (const auto& theElement: theMap)
		pairs.emplace_back(theElement);

	// Stable, so that full draws go by name on every platform.
	std::ranges::stable_sort(pairs, [](const std::pair<std::string, std::pair<double, double>>& a, const std::pair<std::string, std::pair<double, double>>& b) {
		if (a.second.first > b.second.first)
			return true;
		if (b.second.first > a.second.first)
			return false;
		// A draw goes to the less progressive law. The more progressive one tends to need institutions the country can't afford.
		return a.second.second < b.second.second;
	});

	for (const auto& key: pairs | std::views::keys)
		sorted.emplace_back(key);

	return sorted;
}
} // namespace


void mappers::LawMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading Law Mapping Rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << lawGroups.size() << " law groups loaded.";
}

void mappers::LawMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LawMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& lawGroupName, std::istream& theStream) {
		const LawGroup lawGroup(theStream);
		if (!lawGroups.emplace(lawGroupName, lawGroup.getLaws()).second)
			return; // The first one wins.
		groupOrder.emplace_back(lawGroupName);
		if (lawGroup.isCoastalOnly())
			coastalOnlyGroups.emplace(lawGroupName);
		if (!lawGroup.getSocialHierarchy().empty())
			groupSocialHierarchies.emplace(lawGroupName, lawGroup.getSocialHierarchy());
		if (!lawGroup.getLiterateFallback().empty())
			literateFallbacks.emplace(lawGroupName, lawGroup.getLiterateFallback());
	});
}

std::optional<std::string> mappers::LawMapper::grantLawFromGroup(const std::string& lawGroup, const V3::Country& country) const
{
	if (!lawGroups.contains(lawGroup) || !country.getSourceCountry())
		return std::nullopt;
	if (coastalOnlyGroups.contains(lawGroup) && !country.isCoastal())
		return std::nullopt;
	if (const auto& hierarchyItr = groupSocialHierarchies.find(lawGroup);
		 hierarchyItr != groupSocialHierarchies.end() && hierarchyItr->second != country.getProcessedData().socialHierarchy)
		return std::nullopt;

	const auto& existingLaws = country.getProcessedData().laws;
	const auto& existingTechs = country.getProcessedData().techs;
	const auto& groupLaws = lawGroups.at(lawGroup);

	// do we already have a law from this group? If so bail on everything!
	if (std::ranges::any_of(groupLaws | std::views::keys, [&existingLaws](const auto& lawName) {
			 return existingLaws.contains(lawName);
		 }))
		return std::nullopt;

	std::map<std::string, std::pair<double, double>> lawScores; // how strong selections are these laws. Law -> pair<score, progressiveness>.
	std::set<std::string> nonBlockedLaws;								// these laws are *not* a match but are not blocked. Used for fallbacks.
	scoreLaws(groupLaws, country, lawScores, nonBlockedLaws);

	// then sort the lawScores, highest match first, and go to the first law that doesn't block.
	for (const auto& lawName: sortLaws(lawScores))
		if (!isLawBlocked(lawName, existingLaws, existingTechs))
			return lawName;

	// failing all, well, look to "unselections" - laws that don't match at all but that aren't technically forbidden.
	// We pick the cheapest one: one that needs no institution if at all possible, and the least progressive of those. A too progressive law
	// brings institutions the country can't pay for and industry its pops can't staff. No worries at picking ancient laws (slave trade and
	// such) since law_map.txt lists them only where they belong, and only listed laws are ever considered.
	if (const auto& cheapest = pickCheapestLaw(nonBlockedLaws); cheapest)
		return cheapest;

	Log(LogLevel::Debug) << "Zero law matches for " << country.getTag() << " in group: " << lawGroup;
	return std::nullopt;
}

void mappers::LawMapper::scoreLaws(const Laws& groupLaws,
	 const V3::Country& country,
	 std::map<std::string, std::pair<double, double>>& lawScores,
	 std::set<std::string>& nonBlockedLaws) const
{
	// A country without a government type (modded, broken) still has laws and policies to vote with.
	const auto& government = country.getSourceCountry()->getGovernmentType();
	const auto& elements = country.getSourceCountry()->getGovernmentElements();
	const auto& existingLaws = country.getProcessedData().laws;
	const auto& existingTechs = country.getProcessedData().techs;

	for (const auto& [lawName, lawMapping]: groupLaws)
	{
		if (!laws.contains(lawName))
		{
			Log(LogLevel::Warning) << "We're trying to map to law: " << lawName << " that has no definition! Skipping.";
			continue;
		}
		if (lawMapping.isOldWorldOnly() && !country.getProcessedData().oldWorld)
			continue;
		if (!isLawVisible(lawMapping, country))
			continue;
		if (!lawMapping.getRequiredGovernments().empty() && !lawMapping.getRequiredGovernments().contains(government))
			continue;

		const auto score = lawMapping.getScore(government, elements);
		if (score > 0) // can't place laws with 0 score since they may be nominally incompatible with our country (monarchy instead of republic etc).
			lawScores.emplace(lawName, std::pair{score, laws.at(lawName).progressiveness});
		else if (score == 0.0 && !isLawBlocked(lawName, existingLaws, existingTechs))
			nonBlockedLaws.emplace(lawName); // we can use these is push comes to shove.
	}
}

bool mappers::LawMapper::canGrantLaw(const std::string& lawName, const V3::Country& country) const
{
	return laws.contains(lawName) && !isLawBlocked(lawName, country.getProcessedData().laws, country.getProcessedData().techs);
}

bool mappers::LawMapper::isLawBlocked(const std::string& lawName, const std::set<std::string>& existingLaws, const std::set<std::string>& existingTechs) const
{
	const auto& law = laws.at(lawName);
	return isBlockedByExistingLaws(lawName, law, existingLaws) || !requirementsMet(law, existingLaws, existingTechs);
}

bool mappers::LawMapper::isBlockedByExistingLaws(const std::string& lawName, const V3::Law& law, const std::set<std::string>& existingLaws) const
{
	// Blocking goes both ways. Private schools disallow state religion, but state religion doesn't say it disallows private schools,
	// so a church and state law coming after education must look at what education already has.
	for (const auto& existingLaw: existingLaws)
	{
		if (law.blockingLaws.contains(existingLaw))
			return true;
		if (const auto& existing = laws.find(existingLaw); existing != laws.end() && existing->second.blockingLaws.contains(lawName))
			return true;
	}
	return false;
}

bool mappers::LawMapper::requirementsMet(const V3::Law& law, const std::set<std::string>& existingLaws, const std::set<std::string>& existingTechs) const
{
	// unlocking_laws from our own group are about enacting a law in-game (legacy slavery only comes after the slave trade). At game start
	// we set laws, we don't enact them, and a group holds one law only, so those can never be met and don't count. Counting them would
	// keep legacy slavery from everyone.
	std::set<std::string> requiredLaws;
	for (const auto& requiredLaw: law.requiredLaws)
		if (!laws.contains(requiredLaw) || laws.at(requiredLaw).group != law.group)
			requiredLaws.emplace(requiredLaw);

	return holdsAnyOf(existingLaws, requiredLaws) && holdsAnyOf(existingLaws, law.requiredLawsOr) && holdsAnyOf(existingTechs, law.requiredTechs);
}

bool mappers::LawMapper::holdsAnyOf(const std::set<std::string>& held, const std::set<std::string>& required)
{
	// Nothing required is met by anything.
	return required.empty() || std::ranges::any_of(required, [&held](const auto& item) {
		return held.contains(item);
	});
}

bool mappers::LawMapper::isLawVisible(const LawMapping& lawMapping, const V3::Country& country)
{
	// Vic3 swaps out at game start any law its is_visible or can_enact rejects, and complains about it. These are the conditions it
	// asks for that we can tell: who we are, our state religion, our primary cultures, and whether we border decentralized lands.
	const auto& data = country.getProcessedData();
	if (lawMapping.isFrontierOnly() && !data.frontier)
		return false;
	if (!lawMapping.getReligions().empty() && !lawMapping.getReligions().contains(data.religion))
		return false;
	// Tags and cultures: a country matching either will do, as manorialism is for Austria and for Romanians and Poles.
	if (!lawMapping.getTags().empty() || !lawMapping.getCultures().empty())
	{
		const auto tagMatch = lawMapping.getTags().contains(country.getTag());
		const auto cultureMatch = std::ranges::any_of(data.cultures, [&](const auto& culture) {
			return lawMapping.getCultures().contains(culture);
		});
		if (!tagMatch && !cultureMatch)
			return false;
	}
	if (lawMapping.getNotTags().contains(country.getTag()))
		return false;
	if (std::ranges::any_of(data.cultures, [&](const auto& culture) {
			 return lawMapping.getNotCultures().contains(culture);
		 }))
		return false;
	return true;
}

std::optional<std::string> mappers::LawMapper::pickCheapestLaw(const std::set<std::string>& nonBlockedLaws) const
{
	std::optional<std::string> cheapest;
	for (const auto& lawName: nonBlockedLaws)
	{
		if (!cheapest)
		{
			cheapest = lawName;
			continue;
		}
		const auto& law = laws.at(lawName);
		const auto& best = laws.at(*cheapest);
		const auto lawCosts = !law.institution.empty();
		const auto bestCosts = !best.institution.empty();
		if (lawCosts != bestCosts)
		{
			if (!lawCosts)
				cheapest = lawName;
			continue;
		}
		if (law.progressiveness < best.progressiveness)
			cheapest = lawName;
	}
	return cheapest;
}

std::optional<std::string> mappers::LawMapper::getLiterateFallback(const std::string& lawGroup) const
{
	if (const auto& fallbackItr = literateFallbacks.find(lawGroup); fallbackItr != literateFallbacks.end())
		return fallbackItr->second;
	return std::nullopt;
}

std::optional<std::string> mappers::LawMapper::getDiscrimination(const std::string& lawName) const
{
	for (const auto& groupLaws: lawGroups | std::views::values)
		if (const auto& lawItr = groupLaws.find(lawName); lawItr != groupLaws.end() && !lawItr->second.getDiscrimination().empty())
			return lawItr->second.getDiscrimination();
	return std::nullopt;
}
