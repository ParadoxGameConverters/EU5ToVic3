#include "EU5Country.h"
#include "CommonRegexes.h"
#include "CountryName.h"
#include "ImplementedObject.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ProvinceManager/EU5Location.h"
#include <algorithm>
#include <ranges>
#include <sstream>

namespace
{
// A great power in EU5 is whoever has enough great power points. The save keeps only the ranking, and the top 8 are as good a cut as any.
constexpr int GREAT_POWER_COUNT = 8;

// How far must a societal value lean (-100 to 100) before it says something about us?
constexpr int SOCIETAL_VALUE_LEANING = 30;
} // namespace

EU5::Country::Country(std::string theTag, const int theID): tag(std::move(theTag)), countryID(theID)
{
}

EU5::Country::Country(std::istream& theStream, const int theID): countryID(theID)
{
	registerKeys();
	registerGovernmentKeys();
	parseStream(theStream);
	clearAllRegisteredKeywords();
}

void EU5::Country::registerKeys()
{
	registerKeyword("country_name", [this](std::istream& theStream) {
		const CountryName theName(theStream);
		nameKey = theName.getNameKey();
		adjectiveKey = theName.getAdjectiveKey();
		playerGivenName = theName.getPlayerGivenName();
	});
	registerKeyword("flag", [this](std::istream& theStream) {
		flagKey = commonItems::getString(theStream);
	});
	registerKeyword("definition", [this](std::istream& theStream) {
		definition = commonItems::getString(theStream);
	});
	registerKeyword("country_type", [this](std::istream& theStream) {
		countryType = commonItems::getString(theStream);
	});
	registerKeyword("country_rank_history", [this](std::istream& theStream) {
		// { { country_rank=rank_duchy } { country_rank=rank_kingdom } } - last one is current.
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			rankParser.parseStream(blobStream);
		}
	});
	registerKeyword("government", [this](std::istream& theStream) {
		governmentParser.parseStream(theStream);
	});
	registerKeyword("currency_data", [this](std::istream& theStream) {
		currencyParser.parseStream(theStream);
	});
	registerKeyword("primary_culture", [this](std::istream& theStream) {
		primaryCultureID = commonItems::getInt(theStream);
	});
	registerKeyword("accepted_cultures", [this](std::istream& theStream) {
		for (const auto& cultureID: commonItems::getInts(theStream))
			acceptedCultureIDs.emplace(cultureID);
	});
	registerKeyword("tolerated_cultures", [this](std::istream& theStream) {
		for (const auto& cultureID: commonItems::getInts(theStream))
			toleratedCultureIDs.emplace(cultureID);
	});
	registerKeyword("primary_religion", [this](std::istream& theStream) {
		religionID = commonItems::getInt(theStream);
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		capitalID = commonItems::getInt(theStream);
	});
	registerKeyword("owned_locations", [this](std::istream& theStream) {
		ownedLocationIDs = commonItems::getInts(theStream);
	});
	registerKeyword("core_locations", [this](std::istream& theStream) {
		for (const auto& locationID: commonItems::getInts(theStream))
			coreLocationIDs.emplace(locationID);
	});
	registerStandingKeys();
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	registerSubParserKeys();
}

void EU5::Country::registerStandingKeys()
{
	registerKeyword("color", [this](std::istream& theStream) {
		try
		{
			color = commonItems::Color::Factory().getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Country " << countryID << " has a broken color: " << e.what();
		}
	});
	registerKeyword("court_language", [this](std::istream& theStream) {
		courtLanguage = commonItems::getString(theStream);
	});
	registerKeyword("researched_advances", [this](std::istream& theStream) {
		// researched_advances={ written_alphabet=yes ... }
		for (const auto& [advance, value]: commonItems::assignments(theStream).getAssignments())
			if (value == "yes")
				advances.emplace(advance);
	});
	registerKeyword("institutions", [this](std::istream& theStream) {
		for (const auto& [institution, value]: commonItems::assignments(theStream).getAssignments())
			if (value == "yes")
				institutions.emplace(institution);
	});
	registerKeyword("variables", [this](std::istream& theStream) {
		// variables={ data={ { flag=auto_coin_minting data={...} } } }
		variablesParser.parseStream(theStream);
	});
	registerKeyword("great_power_rank", [this](std::istream& theStream) {
		greatPowerRank = commonItems::getInt(theStream);
	});
	registerKeyword("liberty_desire", [this](std::istream& theStream) {
		// The game knows the key, but no subject in a 1337 start save carries it. We take it where it's there.
		libertyDesire = commonItems::getDouble(theStream);
	});
	registerKeyword("score", [this](std::istream& theStream) {
		scoreParser.parseStream(theStream);
	});
	registerKeyword("last_month_gold_income", [this](std::istream& theStream) {
		monthlyGoldIncome = commonItems::getDouble(theStream);
	});
	registerKeyword("last_months_population", [this](std::istream& theStream) {
		population = commonItems::getDouble(theStream);
	});
	registerKeyword("starting_technology_level", [this](std::istream& theStream) {
		startingTechLevel = commonItems::getInt(theStream);
	});
}

void EU5::Country::registerSubParserKeys()
{
	rankParser.registerKeyword("country_rank", [this](std::istream& theStream) {
		countryRank = commonItems::getString(theStream);
	});
	rankParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	currencyParser.registerKeyword("gold", [this](std::istream& theStream) {
		gold = commonItems::getDouble(theStream);
	});
	currencyParser.registerKeyword("stability", [this](std::istream& theStream) {
		stability = commonItems::getDouble(theStream);
	});
	currencyParser.registerKeyword("prestige", [this](std::istream& theStream) {
		prestige = commonItems::getDouble(theStream);
	});
	currencyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	variablesParser.registerKeyword("data", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			flagParser.parseStream(blobStream);
		}
	});
	variablesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	flagParser.registerKeyword("flag", [this](std::istream& theStream) {
		flags.emplace(commonItems::getString(theStream));
	});
	flagParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	scoreParser.registerKeyword("score_place", [this](std::istream& theStream) {
		scorePlace = commonItems::getInt(theStream);
	});
	scoreParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::Country::registerGovernmentKeys()
{
	governmentParser.registerKeyword("type", [this](std::istream& theStream) {
		governmentType = commonItems::getString(theStream);
	});
	governmentParser.registerKeyword("heir_selection", [this](std::istream& theStream) {
		heirSelection = commonItems::getString(theStream);
	});
	governmentParser.registerKeyword("ruler", [this](std::istream& theStream) {
		rulerID = commonItems::getInt(theStream);
	});
	governmentParser.registerKeyword("heir", [this](std::istream& theStream) {
		heirID = commonItems::getInt(theStream);
	});
	governmentParser.registerKeyword("consort", [this](std::istream& theStream) {
		consortID = commonItems::getInt(theStream);
	});
	governmentParser.registerKeyword("implemented_laws", [this](std::istream& theStream) {
		lawsParser.parseStream(theStream);
	});
	governmentParser.registerKeyword("implemented_reforms", [this](std::istream& theStream) {
		const auto& theReforms = getImplementedObjects(theStream);
		reforms.insert(theReforms.begin(), theReforms.end());
	});
	governmentParser.registerKeyword("implemented_privileges", [this](std::istream& theStream) {
		const auto& thePrivileges = getImplementedObjects(theStream);
		privileges.insert(thePrivileges.begin(), thePrivileges.end());
	});
	governmentParser.registerKeyword("societal_values", [this](std::istream& theStream) {
		for (const auto& [societalValue, value]: commonItems::assignments(theStream).getAssignments())
			try
			{
				societalValues[societalValue] = std::stoi(value);
			}
			catch (const std::exception&)
			{
				Log(LogLevel::Warning) << "Country " << countryID << " has a broken societal value " << societalValue << " = " << value << ". Ignoring.";
			}
	});
	governmentParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	lawsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& law, std::istream& theStream) {
		// feudal_de_jure_law={ date=1333.4.1 days=730 object=by_tradition }
		if (const ImplementedObject policy(theStream); policy.getObject())
			laws[law] = *policy.getObject();
	});
}

void EU5::Country::clearAllRegisteredKeywords()
{
	clearRegisteredKeywords();
	rankParser.clearRegisteredKeywords();
	governmentParser.clearRegisteredKeywords();
	lawsParser.clearRegisteredKeywords();
	currencyParser.clearRegisteredKeywords();
	variablesParser.clearRegisteredKeywords();
	flagParser.clearRegisteredKeywords();
	scoreParser.clearRegisteredKeywords();
}

std::string EU5::Country::getName(const std::string& language) const
{
	if (namesByLanguage.contains(language))
		return namesByLanguage.at(language);

	// if we're lacking a specific language, try with english.
	if (namesByLanguage.contains("english"))
		return namesByLanguage.at("english");

	// otherwise, eh.
	return std::string();
}

std::string EU5::Country::getAdjective(const std::string& language) const
{
	if (adjectivesByLanguage.contains(language))
		return adjectivesByLanguage.at(language);
	if (adjectivesByLanguage.contains("english"))
		return adjectivesByLanguage.at("english");
	return std::string();
}

void EU5::Country::applyPlayerGivenName()
{
	if (playerGivenName.empty())
		return;

	// The player typed the name in once, for every language. English goes in first so that a country with no names at all
	// still gets it, and getName's english fallback hands it to every other language.
	namesByLanguage["english"] = playerGivenName;
	for (auto& name: namesByLanguage | std::views::values)
		name = playerGivenName;

	// A renamed colony keeps the adjective of the location EU5 named it after ("Nomlaki" for "Polish California"), which is worse
	// than none. Unless the save names an adjective of ours, the name set above will double as an adjective.
	if (!adjectiveKey.empty())
		return;
	adjectivesByLanguage["english"] = playerGivenName;
	for (auto& adjective: adjectivesByLanguage | std::views::values)
		adjective = playerGivenName;
}

bool EU5::Country::isGP() const
{
	return greatPowerRank > 0 && greatPowerRank <= GREAT_POWER_COUNT;
}

double EU5::Country::getLiteracy() const
{
	double people = 0;
	double literates = 0;
	for (const auto& location: locations)
		for (const auto& pop: location->getPops())
		{
			if (pop.getSize() <= 0 || pop.getLiteracy() < 0)
				continue;
			people += pop.getSize();
			literates += pop.getSize() * std::min(pop.getLiteracy(), 100.0);
		}
	if (people <= 0)
		return 0;
	return literates / people;
}

double EU5::Country::getAverageDevelopment() const
{
	if (locations.empty())
		return 0;
	double development = 0;
	for (const auto& location: locations)
		development += location->getDevelopment();
	return development / static_cast<double>(locations.size());
}

bool EU5::Country::ownsRawMaterial(const std::string& rawMaterial) const
{
	return std::ranges::any_of(locations, [&rawMaterial](const auto& location) {
		return location->getRawMaterial() == rawMaterial;
	});
}

std::set<std::string> EU5::Country::getSocietalValueLeanings() const
{
	std::set<std::string> leanings;
	for (const auto& [societalValue, value]: societalValues)
	{
		const auto separator = societalValue.find("_vs_");
		if (separator == std::string::npos || value < -100 || value > 100) // -999 is "not applicable to us".
			continue;
		if (value <= -SOCIETAL_VALUE_LEANING)
			leanings.emplace(societalValue.substr(0, separator));
		else if (value >= SOCIETAL_VALUE_LEANING)
			leanings.emplace(societalValue.substr(separator + 4));
	}
	return leanings;
}

std::set<std::string> EU5::Country::getGovernmentElements() const
{
	std::set<std::string> elements;
	if (!governmentType.empty())
		elements.emplace(governmentType);
	for (const auto& [law, policy]: laws)
	{
		elements.emplace(law);
		if (!policy.empty())
			elements.emplace(policy);
	}
	elements.insert(reforms.begin(), reforms.end());
	elements.insert(privileges.begin(), privileges.end());
	const auto leanings = getSocietalValueLeanings();
	elements.insert(leanings.begin(), leanings.end());
	return elements;
}

void EU5::Country::setOverlord(const std::string& theOverlord, const std::string& theSubjectType)
{
	overlord = theOverlord;
	subjectType = theSubjectType;
}

void EU5::Country::takeTag(const std::string& theTag)
{
	tag = theTag;
	nameKey = theTag;
	adjectiveKey.clear();
	flagKey = theTag;
	color.reset();
}

void EU5::Country::retagRelation(const std::string& oldTag, const std::string& newTag)
{
	if (overlord == oldTag)
		overlord = newTag;
	for (auto* relations: {&subjects, &allies, &rivals})
		if (relations->erase(oldTag))
			relations->emplace(newTag);
	if (auto truce = truces.extract(oldTag); !truce.empty())
	{
		truce.key() = newTag;
		truces.insert(std::move(truce));
	}
}

void EU5::Country::eatCountry(Country& target)
{
	// auto-cannibalism is forbidden
	if (target.tag == tag)
		return;

	// A Vic3 country has one tech level, so when peers merge (a German union, a shogunate), the merger's techs are those of all its land:
	// averaged by the number of locations each of the two holds. Our own subjects get no say. A big backward subject we take in
	// is still ruled by us, and shouldn't drag us down with it.
	const auto ownSubject = target.overlord == tag;
	auto totalLocations = static_cast<double>(locations.size() + target.locations.size());
	if (totalLocations == 0.0)
		totalLocations = 1;
	const auto myWeight = static_cast<double>(locations.size()) / totalLocations;
	const auto targetWeight = static_cast<double>(target.locations.size()) / totalLocations;

	if (!target.locations.empty())
	{
		for (const auto& location: target.locations)
		{
			location->setOwnerTag(tag);
			location->setControllerTag(tag);
			locations.emplace_back(location);
		}
		ownedLocationIDs.insert(ownedLocationIDs.end(), target.ownedLocationIDs.begin(), target.ownedLocationIDs.end());

		if (!ownSubject)
		{
			admTech = myWeight * admTech + targetWeight * target.admTech;
			dipTech = myWeight * dipTech + targetWeight * target.dipTech;
			milTech = myWeight * milTech + targetWeight * target.milTech;
			prestige = myWeight * prestige + targetWeight * target.prestige;
		}
		population += target.population;
		gold += target.gold;
		monthlyGoldIncome += target.monthlyGoldIncome;
		debt += target.debt;
		credit += target.credit;
	}
	coreLocationIDs.insert(target.coreLocationIDs.begin(), target.coreLocationIDs.end());

	// Their subjects are ours now. If we were theirs, we're nobody's.
	for (const auto& subject: target.subjects)
		if (subject != tag)
			subjects.emplace(subject);
	subjects.erase(target.tag);
	if (overlord == target.tag)
		clearOverlord();

	// An empty husk, for filterDeadNations to sweep up.
	target.locations.clear();
	target.ownedLocationIDs.clear();
	target.coreLocationIDs.clear();
	target.subjects.clear();
}

void EU5::Country::giveLocation(const std::shared_ptr<Location>& location, Country& receiver)
{
	if (!location || receiver.tag == tag || std::ranges::find(locations, location) == locations.end())
		return;

	std::erase(locations, location);
	std::erase(ownedLocationIDs, location->getID());
	location->setOwnerTag(receiver.tag);
	location->setControllerTag(receiver.tag);
	receiver.locations.emplace_back(location);
	receiver.ownedLocationIDs.emplace_back(location->getID());

	const auto people = location->getPopulation();
	population = std::max(population - people, 0.0);
	receiver.population += people;

	if (coreLocationIDs.erase(location->getID()))
	{
		receiver.coreLocationIDs.emplace(location->getID());
		auto cores = location->getCores();
		cores.erase(tag);
		cores.emplace(receiver.tag);
		location->setCores(cores);
	}
}
