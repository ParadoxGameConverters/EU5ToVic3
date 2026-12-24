#include "CountryManager.h"
#include "AdvanceLoader/AdvanceLoader.h"
#include "CharacterManager/CharacterManager.h"
#include "CoastalMapper/CoastalMapper.h"
#include "ColonialCleanupMapper/ColonialCleanupMapper.h"
#include "CommonRegexes.h"
#include "CountrySetupLoader/CountrySetupLoader.h"
#include "CultureManager/CultureManager.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "Log.h"
#include "NationMergeMapper/NationMergeMapper.h"
#include "ParserHelpers.h"
#include "ProvinceManager/EU5Location.h"
#include "ProvinceManager/ProvinceManager.h"
#include "RegionManager/RegionManager.h"
#include "ReligionManager/ReligionManager.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <ranges>

void EU5::CountryManager::loadCountries(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	tagsParser.clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();

	assignTags();
}

void EU5::CountryManager::registerKeys()
{
	registerKeyword("tags", [this](std::istream& theStream) {
		tagsParser.parseStream(theStream);
	});
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	tagsParser.registerRegex(commonItems::integerRegex, [this](const std::string& countryID, std::istream& theStream) {
		tags.emplace(std::stoi(countryID), commonItems::getString(theStream));
	});
	tagsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& countryID, std::istream& theStream) {
		// Countries that are gone for good may be left as 123=none.
		const auto newCountry = std::make_shared<Country>(theStream, std::stoi(countryID));
		if (newCountry->foundScalar())
			return;
		countriesByID.emplace(newCountry->getID(), newCountry);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::CountryManager::loadLoans(std::istream& theStream)
{
	double amount = 0;
	std::optional<int> borrower;
	std::optional<int> lender;
	commonItems::parser loanParser;
	loanParser.registerKeyword("amount", [&amount](std::istream& loanStream) {
		amount = commonItems::getDouble(loanStream);
	});
	loanParser.registerKeyword("borrower", [&borrower](std::istream& loanStream) {
		borrower = commonItems::getInt(loanStream);
	});
	loanParser.registerKeyword("lender", [&lender](std::istream& loanStream) {
		lender = commonItems::getInt(loanStream);
	});
	loanParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser loanDatabaseParser;
	loanDatabaseParser.registerRegex(commonItems::integerRegex, [&](const std::string& /*loanID*/, std::istream& loanStream) {
		// Paid off loans stay behind as 123=none. Most loans come from nobody in particular; those that come from a bank house
		// (a country too) are paid back to it when we convert.
		amount = 0;
		borrower.reset();
		lender.reset();
		loanParser.parseStream(loanStream);
		if (!std::isfinite(amount) || amount <= 0)
			return;
		if (borrower)
			debtsByCountryID[*borrower] += amount;
		if (lender)
			creditsByCountryID[*lender] += amount;
	});
	loanDatabaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser loanManagerParser;
	loanManagerParser.registerKeyword("database", [&loanDatabaseParser](std::istream& databaseStream) {
		loanDatabaseParser.parseStream(databaseStream);
	});
	loanManagerParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	loanManagerParser.parseStream(theStream);
}

void EU5::CountryManager::linkLoans() const
{
	auto counter = 0;
	auto lost = 0;
	for (const auto& [countryID, debt]: debtsByCountryID)
	{
		if (const auto& country = getCountry(countryID); country)
		{
			country->setDebt(debt);
			++counter;
		}
		else
			++lost; // a country that's gone, its debts with it.
	}
	Log(LogLevel::Info) << "<> " << counter << " countries are in debt, " << lost << " debtors have bankrupted.";

	// Only a lender on the map, with a location to its name, gets its money back. Bank houses mostly have none.
	counter = 0;
	lost = 0;
	for (const auto& [countryID, credit]: creditsByCountryID)
	{
		if (const auto& country = getCountry(countryID); country && !country->getLocations().empty())
		{
			country->setCredit(credit);
			++counter;
		}
		else
			++lost;
	}
	Log(LogLevel::Info) << "<> " << counter << " countries are lenders, " << lost << " lenders have bankrupted.";
}

void EU5::CountryManager::assignTags()
{
	// Tags are in the tags block. Should one be missing we can try the country's definition, which usually is the tag it was born as.
	std::map<int, std::shared_ptr<Country>> taggedCountries;
	for (const auto& [countryID, country]: countriesByID)
	{
		std::string tag;
		if (const auto& tagItr = tags.find(countryID); tagItr != tags.end())
			tag = tagItr->second;
		else if (!country->getDefinition().empty())
		{
			tag = country->getDefinition();
			Log(LogLevel::Warning) << "Country " << countryID << " has no tag! Using its definition " << tag << " instead.";
		}
		else
		{
			Log(LogLevel::Warning) << "Country " << countryID << " has no tag and no definition! Dropping it.";
			continue;
		}

		if (countries.contains(tag))
		{
			Log(LogLevel::Warning) << "Country " << countryID << " claims tag " << tag << " which belongs to country " << countries.at(tag)->getID()
										  << "! Dropping it.";
			continue;
		}

		country->setTag(tag);
		countries.emplace(tag, country);
		taggedCountries.emplace(countryID, country);
	}
	countriesByID.swap(taggedCountries);
}

std::shared_ptr<EU5::Country> EU5::CountryManager::getCountry(const int theID) const
{
	if (const auto& countryItr = countriesByID.find(theID); countryItr != countriesByID.end())
		return countryItr->second;
	return nullptr;
}

std::shared_ptr<EU5::Country> EU5::CountryManager::getSurvivor(int theID) const
{
	// An eater may have been eaten in turn.
	for (auto hops = assimilatorIDs.size() + countriesByID.size(); hops > 0; --hops)
	{
		if (const auto& itr = assimilatorIDs.find(theID); itr != assimilatorIDs.end())
			theID = itr->second;
		else if (const auto& country = getCountry(theID); country && country->getAssimilatorID())
			theID = *country->getAssimilatorID();
		else
			break;
	}
	return getCountry(theID);
}

std::shared_ptr<EU5::Country> EU5::CountryManager::getCountry(const std::string& theTag) const
{
	if (const auto& countryItr = countries.find(theTag); countryItr != countries.end())
		return countryItr->second;
	return nullptr;
}

void EU5::CountryManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	auto brokenLinks = 0;
	for (const auto& country: countries | std::views::values)
	{
		if (const auto& primaryID = country->getPrimaryCultureID(); primaryID)
		{
			if (const auto& cultureName = cultureManager.getCultureName(*primaryID); cultureName)
			{
				country->setPrimaryCulture(*cultureName);
				++counter;
			}
			else
			{
				Log(LogLevel::Debug) << country->getTag() << " has primary culture " << *primaryID << " which has no definition. Leaving it cultureless.";
				++brokenLinks;
			}
		}
		for (const auto& cultureID: country->getAcceptedCultureIDs())
			if (const auto& cultureName = cultureManager.getCultureName(cultureID); cultureName)
				country->addAcceptedCulture(*cultureName);
			else
			{
				Log(LogLevel::Debug) << country->getTag() << " accepts culture " << cultureID << " which has no definition. Ignoring.";
				++brokenLinks;
			}
		for (const auto& cultureID: country->getToleratedCultureIDs())
			if (const auto& cultureName = cultureManager.getCultureName(cultureID); cultureName)
				country->addToleratedCulture(*cultureName);
			else
			{
				Log(LogLevel::Debug) << country->getTag() << " tolerates culture " << cultureID << " which has no definition. Ignoring.";
				++brokenLinks;
			}
	}
	Log(LogLevel::Info) << "<> " << counter << " countries updated.";
	if (brokenLinks > 0)
		Log(LogLevel::Warning) << brokenLinks << " country cultures (primary, accepted or tolerated) have no definition. Ignored them.";
}

void EU5::CountryManager::linkReligions(const ReligionManager& religionManager) const
{
	auto counter = 0;
	auto godless = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto& religionID = country->getReligionID();
		if (!religionID)
			continue;
		if (const auto& religionName = religionManager.getReligionName(*religionID); religionName)
		{
			country->setReligion(*religionName);
			++counter;
		}
		else
		{
			Log(LogLevel::Debug) << country->getTag() << " has religion " << *religionID << " which has no definition. Leaving it godless.";
			++godless;
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " countries updated.";
	if (godless > 0)
		Log(LogLevel::Warning) << godless << " countries have a religion without a definition. Left them godless.";
}

void EU5::CountryManager::linkLocations(const ProvinceManager& provinceManager) const
{
	// Locations know their owners (and were told their tags already), so we just file them with their owners.
	auto counter = 0;
	for (const auto& location: provinceManager.getAllLocations() | std::views::values)
	{
		if (location->getOwnerTag().empty())
			continue;
		if (const auto& owner = getCountry(location->getOwnerTag()); owner)
		{
			owner->addLocation(location);
			++counter;
		}
	}

	// Locations don't say whose capital they are, countries do. Each capital location hears it from us.
	auto capitalCounter = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto& capitalID = country->getCapitalID();
		if (!capitalID)
			continue;
		const auto& capital = provinceManager.getSeenLocationByID(*capitalID);
		if (!capital)
		{
			if (!country->getLocations().empty())
				Log(LogLevel::Warning) << country->getTag() << " has capital " << *capitalID << " which doesn't exist! It will have to make do.";
			continue;
		}
		if (capital->getOwnerTag() != country->getTag())
		{
			// Capitals of dead and exiled countries are someone else's now. A landless one may still remember where it was at home, and
			// its Vic3 definition will want a capital somewhere.
			if (country->getLocations().empty())
				capital->addCapital(country->getTag());
			continue;
		}
		capital->addCapital(country->getTag());
		country->setCapital(capital->getName());
		++capitalCounter;
	}

	Log(LogLevel::Info) << "<> " << counter << " locations and " << capitalCounter << " capitals filed with their owners.";
}

void EU5::CountryManager::linkCharacters(const CharacterManager& characterManager) const
{
	linkCourts(characterManager);
	linkCommanders(characterManager);
}

void EU5::CountryManager::linkCourts(const CharacterManager& characterManager) const
{
	auto counter = 0;
	auto goneCounter = 0;
	for (const auto& country: countries | std::views::values)
	{
		if (const auto& rulerID = country->getRulerID(); rulerID)
		{
			if (const auto& ruler = characterManager.getCharacter(*rulerID); ruler)
			{
				country->setRuler(ruler);
				++counter;
			}
			else
				Log(LogLevel::Warning) << country->getTag() << " has ruler " << *rulerID << " who doesn't exist! Interregnum it is.";
		}
		if (const auto& heirID = country->getHeirID(); heirID)
		{
			if (const auto& heir = characterManager.getCharacter(*heirID); heir)
				country->setHeir(heir);
			else
			{
				// EU5 prunes dead characters but doesn't always clear the posts they held. An heir or consort that is gone is just that.
				Log(LogLevel::Debug) << country->getTag() << " has heir " << *heirID << " who doesn't exist! Hunting accident!";
				++goneCounter;
			}
		}
		if (const auto& consortID = country->getConsortID(); consortID)
		{
			if (const auto& consort = characterManager.getCharacter(*consortID); consort)
				country->setConsort(consort);
			else
			{
				Log(LogLevel::Debug) << country->getTag() << " has consort " << *consortID << " who doesn't exist! Papering the marriage over.";
				++goneCounter;
			}
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " rulers seated, " << goneCounter << " heirs and consorts defenestrated.";
}

void EU5::CountryManager::linkCommanders(const CharacterManager& characterManager) const
{
	// Commanders. A character knows its country by ID. A ruler or heir leading troops stays ruler or heir and isn't doubled.
	std::map<int, std::shared_ptr<Country>> countriesByID;
	for (const auto& country: countries | std::views::values)
		countriesByID.emplace(country->getID(), country);
	auto commanderCounter = 0;
	for (const auto& character: characterManager.getCharacters() | std::views::values)
	{
		if (character->isDead() || character->getCommanderRole().empty() || !character->getCountryID())
			continue;
		const auto& country = countriesByID.find(*character->getCountryID());
		if (country == countriesByID.end())
			continue;
		if (country->second->getRulerID() == character->getID() || country->second->getHeirID() == character->getID())
			continue;
		country->second->addCommander(character);
		++commanderCounter;
	}
	Log(LogLevel::Info) << "<> " << commanderCounter << " generals, admirals and explorers report for duty.";
}

void EU5::CountryManager::linkDiplomacy(const DiplomacyManager& diplomacyManager) const
{
	auto subjectCounter = 0;
	auto allianceCounter = 0;
	for (const auto& agreement: diplomacyManager.getAgreements())
	{
		const auto& first = getCountry(agreement.getFirstTag());
		const auto& second = getCountry(agreement.getSecondTag());
		if (!first || !second)
			continue; // Diplomacy manager already complained about these.

		if (agreement.getAgreementClass() == "dependency")
		{
			if (!second->getOverlord().empty() && second->getOverlord() != first->getTag())
				Log(LogLevel::Warning) << second->getTag() << " is a subject of both " << second->getOverlord() << " and " << first->getTag()
											  << "! Keeping the latter.";
			second->setOverlord(first->getTag(), agreement.getAgreementType());
			first->addSubject(second->getTag());
			++subjectCounter;
		}
		else if (agreement.getAgreementType() == "alliance")
		{
			first->addAlly(second->getTag());
			second->addAlly(first->getTag());
			++allianceCounter;
		}
	}

	const auto rivalCounter = linkRivals(diplomacyManager);
	const auto truceCounter = linkTruces(diplomacyManager);

	Log(LogLevel::Info) << "<> " << subjectCounter << " subjects, " << allianceCounter << " alliances, " << rivalCounter << " rivalries and " << truceCounter
							  << " truces updated.";
}

int EU5::CountryManager::linkRivals(const DiplomacyManager& diplomacyManager) const
{
	auto rivalCounter = 0;
	for (const auto& [tag, rivals]: diplomacyManager.getRivals())
		if (const auto& country = getCountry(tag); country)
			for (const auto& rival: rivals)
			{
				country->addRival(rival);
				++rivalCounter;
			}
	return rivalCounter;
}

int EU5::CountryManager::linkTruces(const DiplomacyManager& diplomacyManager) const
{
	auto truceCounter = 0;
	for (const auto& [tag, truces]: diplomacyManager.getTruces())
		if (const auto& country = getCountry(tag); country)
			for (const auto& [target, truceEnd]: truces)
			{
				country->addTruce(target, truceEnd);
				++truceCounter;
			}
	return truceCounter;
}

void EU5::CountryManager::linkInternationalOrganizations(const InternationalOrganizationManager& organizationManager) const
{
	// The Holy Roman Empire. Its leader is the emperor, and everyone in all_members is in it, the emperor included.
	if (const auto& hre = organizationManager.getOrganization("hre"); hre)
	{
		auto emperor = hre->getLeader();
		if (emperor.empty())
			if (const auto& emperors = hre->getCountriesWithStatus("emperor"); !emperors.empty())
				emperor = *emperors.begin();

		auto memberCounter = 0;
		for (const auto& member: hre->getMembers())
			if (const auto& country = getCountry(member); country)
			{
				country->setInHRE();
				++memberCounter;
			}

		auto electorCounter = 0;
		for (const auto& status: {"elector", "archbishop_elector"})
			for (const auto& elector: hre->getCountriesWithStatus(status))
				if (const auto& country = getCountry(elector); country)
				{
					country->setHREElector();
					++electorCounter;
				}

		if (const auto& country = getCountry(emperor); country)
		{
			country->setHREmperor();
			country->setInHRE();
			Log(LogLevel::Info) << "<> The Holy Roman Emperor is " << emperor << ", over " << memberCounter << " members and " << electorCounter << " electors.";
		}
		else
			Log(LogLevel::Warning) << "The Holy Roman Empire has " << memberCounter << " members but no emperor we know of.";
	}
	else
		Log(LogLevel::Info) << "<> There is no Holy Roman Empire. Voltaire would be pleased.";

	// The Middle Kingdom is led by the Celestial Emperor, whoever holds the mandate.
	if (const auto& middleKingdom = organizationManager.getOrganization("middle_kingdom"); middleKingdom)
	{
		if (const auto& country = getCountry(middleKingdom->getLeader()); country)
		{
			country->setCelestialEmperor();
			Log(LogLevel::Info) << "<> The Celestial Emperor is " << country->getTag() << ".";
		}
		else
			Log(LogLevel::Warning) << "The Middle Kingdom has no emperor we know of. Warlord Era!";
	}
}

void EU5::CountryManager::linkAdvances(const AdvanceLoader& advanceLoader) const
{
	// Advances are EU5's tech. We sum them into adm, dip and mil, each weighing as much as its age.
	auto counter = 0;
	std::set<std::string> unknownAdvances;
	for (const auto& country: countries | std::views::values)
	{
		double adm = 0;
		double dip = 0;
		double mil = 0;
		auto age = 0;
		for (const auto& advanceName: country->getAdvances())
		{
			const auto& advance = advanceLoader.getAdvance(advanceName);
			if (!advance)
			{
				unknownAdvances.emplace(advanceName); // A mod that's gone, most likely. Not worth a warning per country.
				continue;
			}
			age = std::max(age, advance->age);
			if (advance->category == "mil")
				mil += advance->age;
			else if (advance->category == "dip")
				dip += advance->age;
			else
				adm += advance->age;
		}
		country->setTechs(adm, dip, mil);
		country->setAge(age);
		if (!country->getAdvances().empty())
			++counter;
	}
	if (!unknownAdvances.empty())
		Log(LogLevel::Warning) << unknownAdvances.size() << " researched advances are unknown to the installation (" << *unknownAdvances.begin()
									  << " and others). They count for nothing.";
	Log(LogLevel::Info) << "<> " << counter << " countries know what they know.";
}

bool EU5::CountryManager::isSameColor(const commonItems::Color& a, const commonItems::Color& b)
{
	// Setup colors are often hsv, and the save writes them back as rgb, so a channel can be off by a rounding or two.
	constexpr auto tolerance = 3;
	const auto& [ar, ag, ab] = a.getRgbComponents();
	const auto& [br, bg, bb] = b.getRgbComponents();
	return std::abs(ar - br) <= tolerance && std::abs(ag - bg) <= tolerance && std::abs(ab - bb) <= tolerance;
}

void EU5::CountryManager::flagCustomColors(const CountrySetupLoader& countrySetupLoader) const
{
	auto counter = 0;
	for (const auto& country: countries | std::views::values)
	{
		if (!country->getColor())
			continue;

		// Our own tag first, then the flag we use and what we're defined as - those change on formations and such.
		bool known = false;
		bool matched = false;
		for (const auto& key: {country->getTag(), country->getFlagKey(), country->getDefinition()})
		{
			if (key.empty())
				continue;
			const auto setupColor = countrySetupLoader.getColor(key);
			if (!setupColor)
				continue;
			known = true;
			if (isSameColor(*country->getColor(), *setupColor))
			{
				matched = true;
				break;
			}
		}

		// Tags the setup doesn't know (colonies, generated tags) keep their EU5 color anyway.
		if (known && !matched)
		{
			country->setCustomColor();
			Log(LogLevel::Debug) << "Country " << country->getTag() << " was repainted in EU5 to " << country->getColor()->outputRgb() << ".";
			++counter;
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " countries were repainted in EU5.";
}

void EU5::CountryManager::flagCustomNames(const CountrySetupLoader& countrySetupLoader) const
{
	// Going by another country's name - a dynasty's (Yuan ruling China) or a formable's - is a choice. Going by a location's name, as
	// colonies and rebels do, is just EU5 not having a better idea, and the Vic3 tag's own name beats that. A name the player typed in
	// is a choice too, whatever EU5 had in mind.
	auto counter = 0;
	auto renamed = 0;
	for (const auto& country: countries | std::views::values)
	{
		if (!country->getPlayerGivenName().empty())
		{
			country->setCustomName();
			Log(LogLevel::Debug) << "Country " << country->getTag() << " was renamed by the player to " << country->getPlayerGivenName() << ".";
			++renamed;
			continue;
		}
		const auto& nameKey = country->getNameKey();
		if (nameKey.empty() || nameKey == country->getTag() || country->getName("english").empty())
			continue;
		if (!countrySetupLoader.containsTag(nameKey) && !countrySetupLoader.getFormables().contains(nameKey))
			continue;
		country->setCustomName();
		Log(LogLevel::Debug) << "Country " << country->getTag() << " goes by " << nameKey << " (" << country->getName("english") << ").";
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " countries go by another country's name, and " << renamed << " by one the player gave them.";
}

void EU5::CountryManager::injectLocalizations(const EU5LocalizationLoader& localizationLoader) const
{
	auto counter = 0;
	auto counterAdj = 0;
	for (const auto& country: countries | std::views::values)
	{
		// country_name is the key, and for most it's the tag. Should it be missing from localizations, we try the tag itself.
		auto nameKey = country->getNameKey();
		if (nameKey.empty() || !localizationLoader.getTextInEachLanguage(nameKey))
			nameKey = country->getTag();

		if (const auto& nameLocalizations = localizationLoader.getTextInEachLanguage(nameKey); nameLocalizations)
			for (const auto& [language, name]: *nameLocalizations)
			{
				country->setLocalizationName(language, resolveReferences(name, language, country->getNameBase(), localizationLoader));
				++counter;
			}
		// Formed and renamed countries say which adjective they use. Everyone else goes by the name.
		auto adjectiveKey = country->getAdjectiveKey();
		if (adjectiveKey.empty() || !localizationLoader.getTextInEachLanguage(adjectiveKey))
			adjectiveKey = nameKey + "_ADJ";

		if (const auto& adjectiveLocalizations = localizationLoader.getTextInEachLanguage(adjectiveKey); adjectiveLocalizations)
			for (const auto& [language, adjective]: *adjectiveLocalizations)
			{
				country->setLocalizationAdjective(language, resolveReferences(adjective, language, country->getNameBase(), localizationLoader));
				++counterAdj;
			}

		// Whatever the player typed in beats all of the above: always the name, and the adjective too unless the save names one of its
		// own (Polish California keeps "Polish").
		country->applyPlayerGivenName();
	}
	Log(LogLevel::Info) << "<> " << counter << " country names and " << counterAdj << " country adjectives loaded.";
}

std::string EU5::CountryManager::resolveReferences(const std::string& text,
	 const std::string& language,
	 const std::string& base,
	 const EU5LocalizationLoader& localizationLoader)
{
	// Names point at other texts: "$qom$" is Qom's name, and a rebel's "$ADJ$ Nobles" takes the adjective of its base. What we can't
	// fill in is left out, rather than shown as $ADJ$.
	std::string resolved;
	size_t position = 0;
	while (position < text.size())
	{
		const auto open = text.find('$', position);
		const auto close = open == std::string::npos ? std::string::npos : text.find('$', open + 1);
		if (close == std::string::npos)
		{
			resolved += text.substr(position);
			break;
		}
		resolved += text.substr(position, open - position);
		if (const auto& replacement = resolveReference(text.substr(open + 1, close - open - 1), language, base, localizationLoader); replacement)
			resolved += *replacement;
		position = close + 1;
	}
	return tidySpaces(resolved);
}

std::optional<std::string> EU5::CountryManager::resolveReference(const std::string& key,
	 const std::string& language,
	 const std::string& base,
	 const EU5LocalizationLoader& localizationLoader)
{
	// $ADJ$ is the base's adjective, a tag's or a location's, or its name where it has none.
	auto replacement = key == "ADJ" && !base.empty() ? lookUpText(base + "_ADJ", language, localizationLoader) : lookUpText(key, language, localizationLoader);
	if (!replacement && key == "ADJ" && !base.empty())
		replacement = lookUpText(base, language, localizationLoader);
	if (replacement && replacement->find('$') != std::string::npos)
		replacement.reset(); // references within references we leave out
	return replacement;
}

std::optional<std::string> EU5::CountryManager::lookUpText(const std::string& key, const std::string& language, const EU5LocalizationLoader& localizationLoader)
{
	if (auto text = localizationLoader.getTextForKey(key, language); text && !text->empty())
		return text;
	if (auto text = localizationLoader.getTextForKey(key, "english"); text && !text->empty())
		return text;
	return std::nullopt;
}

std::string EU5::CountryManager::tidySpaces(const std::string& text)
{
	// Whatever was left out leaves no double or stray spaces behind.
	std::string tidy;
	for (const char character: text)
		if (character != ' ' || (!tidy.empty() && tidy.back() != ' '))
			tidy += character;
	while (!tidy.empty() && tidy.back() == ' ')
		tidy.pop_back();
	return tidy;
}

void EU5::CountryManager::mergeNations(const mappers::NationMergeMapper& nationMergeMapper,
	 const ProvinceManager& provinceManager,
	 const RegionManager& regionManager,
	 const InternationalOrganizationManager& organizationManager,
	 DiplomacyManager& diplomacyManager)
{
	if (nationMergeMapper.getMergeShogunate())
		uniteShogunate(nationMergeMapper.getShogunateMaster(), provinceManager, organizationManager, diplomacyManager);

	// All masters are picked before anyone is merged. A block's master is the first country on its list that still holds land, but
	// 500 years on that one is often gone or a minor. So the biggest independent country with its capital in the block's regions
	// masters instead, if it holds more locations than the listed one (or if none of the listed is left). A country masters one
	// block at most.
	std::vector<std::pair<const mappers::MergeBlock*, std::shared_ptr<Country>>> mergers;
	std::set<std::string> masters;
	for (const auto& mergeBlock: nationMergeMapper.getMergeBlocks())
	{
		if (!mergeBlock.shouldMerge())
			continue;
		const auto& master = pickMergeMaster(mergeBlock, masters, regionManager);
		if (!master)
		{
			Log(LogLevel::Debug) << "Nobody in configurables/merge_nations.txt is around to master "
										<< (mergeBlock.getMasters().empty() ? "a block" : mergeBlock.getMasters().front()) << "'s block. Skipping.";
			continue;
		}
		Log(LogLevel::Info) << " - " << master->getTag() << " masters the merge of "
								  << (mergeBlock.getMasters().empty() ? master->getTag() : mergeBlock.getMasters().front()) << "'s block.";
		mergers.emplace_back(&mergeBlock, master);
		masters.emplace(master->getTag());
	}

	for (const auto& [mergeBlock, master]: mergers)
		mergeBlockIntoMaster(*mergeBlock, *master, masters, provinceManager, regionManager);
}

std::shared_ptr<EU5::Country> EU5::CountryManager::pickMergeMaster(const mappers::MergeBlock& mergeBlock,
	 const std::set<std::string>& masters,
	 const RegionManager& regionManager) const
{
	std::shared_ptr<Country> master;
	if (const auto& masterItr = std::ranges::find_if(mergeBlock.getMasters(),
			  [this, &masters](const auto& tag) {
				  const auto& country = getCountry(tag);
				  return country && !country->getLocations().empty() && !masters.contains(tag);
			  });
		 masterItr != mergeBlock.getMasters().end())
		master = getCountry(*masterItr);

	// A master smaller than its neighbors couldn't eat them, so they'd be left standing beside it. The biggest of them masters instead.
	for (const auto& country: countries | std::views::values)
	{
		if (masters.contains(country->getTag()) || country->getLocations().empty() || !country->getOverlord().empty())
			continue;
		if (!hasCapitalInBlock(*country, mergeBlock, regionManager))
			continue;
		if (!master || country->getLocations().size() > master->getLocations().size())
			master = country;
	}
	return master;
}

void EU5::CountryManager::mergeBlockIntoMaster(const mappers::MergeBlock& mergeBlock,
	 Country& master,
	 const std::set<std::string>& masters,
	 const ProvinceManager& provinceManager,
	 const RegionManager& regionManager) const
{
	for (const auto& slaveTag: mergeBlock.getSlaves())
	{
		if (const auto& slave = getCountry(slaveTag); slave)
			eatCountry(master, *slave, provinceManager);
		else
			Log(LogLevel::Debug) << "Country " << slaveTag << " in configurables/merge_nations.txt isn't around in the save. Skipping.";
	}

	// The small fry's own subjects are ours once their overlord is eaten, so we look again until nobody is left. We measure them all by
	// our size from before the meal.
	const auto masterSize = master.getLocations().size();
	for (auto smallFry = findSmallFry(mergeBlock, master, masterSize, masters, regionManager); !smallFry.empty();
		 smallFry = findSmallFry(mergeBlock, master, masterSize, masters, regionManager))
		for (const auto& country: smallFry)
			eatCountry(master, *country, provinceManager);
}

std::vector<std::shared_ptr<EU5::Country>> EU5::CountryManager::findSmallFry(const mappers::MergeBlock& mergeBlock,
	 const Country& master,
	 const size_t masterSize,
	 const std::set<std::string>& masters,
	 const RegionManager& regionManager) const
{
	// Whoever has their capital in our regions, is smaller than us, and answers to nobody else.
	std::vector<std::shared_ptr<Country>> smallFry;
	for (const auto& country: countries | std::views::values)
	{
		if (masters.contains(country->getTag()) || country->getLocations().empty())
			continue;
		if (country->getLocations().size() >= masterSize)
			continue;
		if (!country->getOverlord().empty() && country->getOverlord() != master.getTag())
			continue;
		if (hasCapitalInBlock(*country, mergeBlock, regionManager))
			smallFry.emplace_back(country);
	}
	return smallFry;
}

bool EU5::CountryManager::hasCapitalInBlock(const Country& country, const mappers::MergeBlock& mergeBlock, const RegionManager& regionManager)
{
	if (country.getCapital().empty())
		return false;
	return std::ranges::any_of(mergeBlock.getRegions(), [&](const auto& region) {
		return regionManager.locationIsInRegion(country.getCapital(), region);
	});
}

void EU5::CountryManager::uniteShogunate(const std::string& shogunateMaster,
	 const ProvinceManager& provinceManager,
	 const InternationalOrganizationManager& organizationManager,
	 DiplomacyManager& diplomacyManager)
{
	const auto& shogunate = organizationManager.getOrganization("japanese_shogunate");
	if (!shogunate)
		return;

	// Japan, if it's alive, eats the shogun and the daimyos. Otherwise the shogun eats the daimyos and becomes Japan.
	auto japan = getCountry(shogunateMaster);
	if (!japan || japan->getLocations().empty())
		japan = getCountry(shogunate->getLeader());
	if (!japan)
	{
		Log(LogLevel::Warning) << "The shogunate has no shogun and there's no " << shogunateMaster << " either. Japan stays divided.";
		return;
	}

	Log(LogLevel::Info) << "-> Uniting Japan under " << japan->getTag();
	std::set<std::string> daimyos = shogunate->getMembers();
	daimyos.emplace(shogunate->getLeader());
	for (const auto& holders: shogunate->getSpecialStatuses() | std::views::values)
		daimyos.insert(holders.begin(), holders.end());

	for (const auto& daimyoTag: daimyos)
		if (const auto& daimyo = getCountry(daimyoTag); daimyo)
			eatCountry(*japan, *daimyo, provinceManager);

	if (!shogunateMaster.empty() && japan->getTag() != shogunateMaster)
		retagCountry(japan, shogunateMaster, provinceManager, diplomacyManager);
}

void EU5::CountryManager::retagCountry(const std::shared_ptr<Country>& country,
	 const std::string& newTag,
	 const ProvinceManager& provinceManager,
	 DiplomacyManager& diplomacyManager)
{
	const auto oldTag = country->getTag();
	Log(LogLevel::Info) << " - " << oldTag << " becomes " << newTag;

	// The tag's old holder is landless or we wouldn't be here. Its cores and subjects come to us, and the tag is free.
	if (const auto& predecessor = getCountry(newTag); predecessor)
	{
		eatCountry(*country, *predecessor, provinceManager);
		assimilatorIDs.emplace(predecessor->getID(), country->getID()); // gone before filterDeadNations gets to see it.
		countries.erase(newTag);
		countriesByID.erase(predecessor->getID());
		tags.erase(predecessor->getID());
	}

	countries.erase(oldTag);
	country->takeTag(newTag);
	countries.emplace(newTag, country);
	tags[country->getID()] = newTag;

	for (const auto& location: provinceManager.getSeenLocations() | std::views::values)
		location->retagCountry(oldTag, newTag);
	for (const auto& other: countries | std::views::values)
		other->retagRelation(oldTag, newTag);
	diplomacyManager.retagCountry(oldTag, newTag);
}

void EU5::CountryManager::eatCountry(Country& master, Country& target, const ProvinceManager& provinceManager) const
{
	if (master.getTag() == target.getTag())
		return;
	Log(LogLevel::Info) << " - " << master.getTag() << " is assimilating " << target.getTag();

	// Locations list who has a core on them, so the target's cores are rewritten there as well.
	for (const auto& coreID: target.getCoreLocationIDs())
		if (const auto& location = provinceManager.getSeenLocationByID(coreID); location)
		{
			auto cores = location->getCores();
			cores.erase(target.getTag());
			cores.emplace(master.getTag());
			location->setCores(cores);
		}

	// The target's subjects now answer to us, under the same subject type (unless we were one of them). The target's own overlord
	// loses it as a subject.
	for (const auto& subjectTag: target.getSubjects())
		if (const auto& subject = getCountry(subjectTag); subject && subjectTag != master.getTag())
			subject->setOverlord(master.getTag(), subject->getSubjectType());
	if (const auto& overlord = getCountry(target.getOverlord()); overlord)
		overlord->removeSubject(target.getTag());

	master.eatCountry(target);
	target.setAssimilatorID(master.getID());
}

void EU5::CountryManager::cleanUpColonies(const mappers::ColonialCleanupMapper& colonialCleanupMapper,
	 const RegionManager& regionManager,
	 const ProvinceManager& provinceManager,
	 const mappers::CoastalMapper& locationAdjacencies,
	 const bool extreme,
	 const bool absorb) const
{
	ColonialCleanupTally tally;
	// Each colonial continent from colonial_cleanup.txt (an EU5 subcontinent such as north_asia), one after another.
	for (const auto& region: colonialCleanupMapper.getRegions())
		for (const auto& country: countries | std::views::values)
		{
			// Only colonizers: countries that rule land on this continent from a capital somewhere else. Whoever has their capital
			// here is at home and keeps their land as it is: natives, the colonies themselves, a power that moved its capital over.
			// Without land there's nothing to hand over, and without a capital we can't tell where a country is at home.
			if (country->getLocations().empty() || country->getCapital().empty() || regionManager.locationIsInRegion(country->getCapital(), region))
				continue;

			// 1. Our colonies and subjects based on this continent, by the region their capital is in.
			auto subjects = sortColonialSubjects(*country, region, regionManager);
			// 2. Extreme: one per region.
			if (extreme)
				uniteRegionalSubjects(*country, subjects, provinceManager, tally);
			// 3. Our land here goes to them.
			handOverColonialLand(*country, region, subjects, regionManager, locationAdjacencies, extreme, tally);
			// 4. Absorb: those that connect to our capital overland join us.
			if (absorb)
				absorbSubjectsNextDoor(*country, region, subjects, regionManager, provinceManager, locationAdjacencies, extreme, tally);
		}

	if (extreme)
		Log(LogLevel::Info) << "<> " << tally.united << " colonies and other subjects united with their neighbors, " << tally.folded
								  << " of them fiefdoms, vassals and such.";
	if (absorb)
		Log(LogLevel::Info) << "<> " << tally.absorbed << " colonies and other subjects next door joined their overlords.";
	Log(LogLevel::Info) << "<> " << tally.handedOver << " colonial locations handed over to colonies, " << tally.keptBack << " kept by their overlords.";
}

EU5::CountryManager::ColonialSubjects EU5::CountryManager::sortColonialSubjects(const Country& country,
	 const std::string& region,
	 const RegionManager& regionManager) const
{
	ColonialSubjects subjects;
	for (const auto& subjectTag: country.getSubjects())
	{
		const auto& subject = getCountry(subjectTag);
		if (!subject || subject->getLocations().empty())
			continue;
		// The EU5 region the subject's capital is in, if that's on this continent. Subjects based elsewhere get none.
		std::optional<std::string> subjectRegion;
		if (!subject->getCapital().empty() && regionManager.locationIsInRegion(subject->getCapital(), region))
			subjectRegion = regionManager.getParentRegionName(subject->getCapital());
		// Every colony may grow into our land here (step 3), even one based elsewhere, from whatever land it holds here. Only those
		// based here are sorted by region, for uniting (step 2) and absorbing (step 4).
		if (subject->isColony())
		{
			subjects.colonies.emplace_back(subject);
			if (subjectRegion)
				subjects.coloniesByRegion[*subjectRegion].emplace_back(subject);
		}
		// Other subjects based here (fiefdoms, vassals, tributaries) are united and absorbed like colonies. They grow into our land only
		// under extreme, once united with the colonies.
		// Personal unions and trade companies are left out of all of it: a union partner is a crown of its own, not our holding, and a
		// trade company carries over into Vic3 as a chartered company. Neither is folded into a colony nor absorbed.
		else if (subjectRegion && subject->getSubjectType() != "personal_union" && !subject->isTradeCompany())
			subjects.otherSubjectsByRegion[*subjectRegion].emplace_back(subject);
	}
	return subjects;
}

void EU5::CountryManager::uniteRegionalSubjects(const Country& country,
	 ColonialSubjects& subjects,
	 const ProvinceManager& provinceManager,
	 ColonialCleanupTally& tally) const
{
	// Our fiefdoms and other subjects there are as much a patchwork as our colonies. They join our colony in their region, or, where we
	// have none, one another under the biggest of them.
	for (const auto& [subjectRegion, regionalSubjects]: subjects.otherSubjectsByRegion)
	{
		auto& regionalColonies = subjects.coloniesByRegion[subjectRegion];
		regionalColonies.insert(regionalColonies.end(), regionalSubjects.begin(), regionalSubjects.end());
		subjects.colonies.insert(subjects.colonies.end(), regionalSubjects.begin(), regionalSubjects.end());
	}

	// Nobody can unite their colonies in game, so each EU5 region gets one colony per colonizer: the biggest one eats the rest. Regions
	// are whatever the EU5 map says, nothing is listed here. In vanilla, for example, all of a colonizer's colonies from New England to
	// Florida lie in east_coast_region and become one, while its colony in Texas, in aridoamerica_region, stays apart from them.
	for (auto& [colonyRegion, regionalColonies]: subjects.coloniesByRegion)
	{
		if (regionalColonies.size() < 2)
			continue;
		std::ranges::sort(regionalColonies, [](const auto& a, const auto& b) {
			if (a->isColony() != b->isColony())
				return a->isColony(); // A colony stays a colony, however small.
			if (a->getLocations().size() != b->getLocations().size())
				return a->getLocations().size() > b->getLocations().size();
			return a->getTag() < b->getTag();
		});
		for (const auto& subject: regionalColonies | std::views::drop(1))
		{
			if (!subject->isColony())
				++tally.folded;
			eatCountry(*regionalColonies.front(), *subject, provinceManager);
		}
		Log(LogLevel::Info) << " - " << country.getTag() << " unites its " << regionalColonies.size() << " subjects in " << colonyRegion << " under "
								  << regionalColonies.front()->getTag();
		tally.united += static_cast<int>(regionalColonies.size() - 1);
		regionalColonies.resize(1);
	}
}

void EU5::CountryManager::handOverColonialLand(Country& country,
	 const std::string& region,
	 const ColonialSubjects& subjects,
	 const RegionManager& regionManager,
	 const mappers::CoastalMapper& locationAdjacencies,
	 const bool extreme,
	 ColonialCleanupTally& tally)
{
	// Our land on this continent, the only land we hand over.
	std::map<std::string, std::shared_ptr<Location>> holdings;
	for (const auto& location: country.getLocations())
		if (regionManager.locationIsInRegion(location->getName(), region))
			holdings.emplace(location->getName(), location);
	if (holdings.empty())
		return;

	// Each location goes to the colony that reaches it first overland. Land no colony reaches stays ours.
	auto claims = spreadColonies(holdings, subjects.colonies, region, regionManager, locationAdjacencies);

	// Extreme: our own land here that no colony grew into (cut off by sea or someone else's land) goes to our colony in its region
	// anyway, if we have one there. Land nobody owns is never ours to hand over.
	if (extreme)
		for (const auto& locationName: holdings | std::views::keys)
		{
			if (claims.contains(locationName))
				continue;
			const auto& locationRegion = regionManager.getParentRegionName(locationName);
			if (!locationRegion)
				continue;
			if (const auto& regionalColonies = subjects.coloniesByRegion.find(*locationRegion); regionalColonies != subjects.coloniesByRegion.end())
				claims.emplace(locationName, regionalColonies->second.front());
		}

	// The hand-over itself. Owner and controller change, population and our cores here go along.
	std::map<std::string, int> receipts;
	for (const auto& [locationName, colony]: claims)
	{
		country.giveLocation(holdings.at(locationName), *colony);
		++receipts[colony->getTag()];
	}
	for (const auto& [colonyTag, count]: receipts)
		Log(LogLevel::Info) << " - " << country.getTag() << " hands " << count << " locations in " << region << " over to " << colonyTag;
	if (claims.size() < holdings.size())
		Log(LogLevel::Debug) << country.getTag() << " keeps " << holdings.size() - claims.size() << " locations in " << region << " no colony of theirs reaches.";
	tally.handedOver += static_cast<int>(claims.size());
	tally.keptBack += static_cast<int>(holdings.size() - claims.size());
}

std::map<std::string, std::shared_ptr<EU5::Country>> EU5::CountryManager::spreadColonies(const std::map<std::string, std::shared_ptr<Location>>& holdings,
	 const std::vector<std::shared_ptr<Country>>& colonies,
	 const std::string& region,
	 const RegionManager& regionManager,
	 const mappers::CoastalMapper& locationAdjacencies)
{
	// Every colony grows into the overlord's land from its own, one location at a time, all at once. Whoever gets somewhere first keeps it.
	// The adjacencies are pregenerated by provinceMapper from locations.png, seas, lakes and wastelands included. Those have no owner, so
	// nobody walks across. The sea crossings from adjacencies.csv (messina;reggiocal) are added on top, so a strait doesn't stop anyone.
	std::map<std::string, std::shared_ptr<Country>> claims;
	std::queue<std::pair<std::string, std::shared_ptr<Country>>> frontier;
	for (const auto& colony: colonies)
		for (const auto& location: colony->getLocations())
			if (regionManager.locationIsInRegion(location->getName(), region))
				frontier.emplace(location->getName(), colony);
	while (!frontier.empty())
	{
		const auto [locationName, colony] = frontier.front();
		frontier.pop();
		for (const auto& neighbor: locationAdjacencies.getAdjacencies(locationName))
			if (holdings.contains(neighbor) && !claims.contains(neighbor))
			{
				claims.emplace(neighbor, colony);
				frontier.emplace(neighbor, colony);
			}
	}
	return claims;
}

void EU5::CountryManager::absorbSubjectsNextDoor(Country& country,
	 const std::string& region,
	 const ColonialSubjects& subjects,
	 const RegionManager& regionManager,
	 const ProvinceManager& provinceManager,
	 const mappers::CoastalMapper& locationAdjacencies,
	 const bool extreme,
	 ColonialCleanupTally& tally) const
{
	// The hand-over turned around. Overseas, our colonies take our land. Where we colonize overland, as Russia does into Siberia, we
	// take our colonies and subjects instead, so that Russia reaches Kamchatka in one piece. A colony or subject joins us when it
	// connects to our capital overland: across our own land, our subjects off this continent, or colonies and subjects that joined us
	// before it. Touching means touching on the map, so colonies across the sea never join. Our subjects based off this continent are
	// only passed through, never candidates: otherwise every country would swallow the vassals around it.
	// It goes location by location, but only over our land and our subjects', with the adjacencies already loaded, so it's quick.

	// A. The candidates: our colonies and subjects based here, as steps 1 and 2 of the cleanup left them.
	const auto candidates = gatherAbsorbCandidates(subjects, extreme);

	// B. Home: our land off this continent, and our subjects' there, as far as it reaches our capital overland.
	auto home = mapHome(country, region, regionManager, locationAdjacencies);

	// C. Our own land here that home hasn't reached yet.
	std::set<std::string> ownHere;
	for (const auto& location: country.getLocations())
		if (regionManager.locationIsInRegion(location->getName(), region))
			ownHere.emplace(location->getName());

	// D. Home grows until nothing new joins it. Each round, our own land here that connects to home becomes home: Siberia we hold
	// ourselves carries home on to the subjects beyond it, while an outpost cut off by sea or someone else's land stays out, and its
	// neighbors with it. Then each candidate touching home joins us, and its land becomes home, so the next round reaches further.
	if (home.empty())
		return;
	do
		spreadAcross(home, ownHere, locationAdjacencies);
	while (absorbCandidatesTouchingHome(country, candidates, home, provinceManager, locationAdjacencies, tally));
}

std::vector<std::shared_ptr<EU5::Country>> EU5::CountryManager::gatherAbsorbCandidates(const ColonialSubjects& subjects, const bool extreme)
{
	std::vector<std::shared_ptr<Country>> candidates;
	for (const auto& regionals: subjects.coloniesByRegion | std::views::values)
		candidates.insert(candidates.end(), regionals.begin(), regionals.end());
	if (!extreme) // extreme folded these into the above already.
		for (const auto& regionals: subjects.otherSubjectsByRegion | std::views::values)
			candidates.insert(candidates.end(), regionals.begin(), regionals.end());
	return candidates;
}

std::set<std::string> EU5::CountryManager::mapHome(const Country& country,
	 const std::string& region,
	 const RegionManager& regionManager,
	 const mappers::CoastalMapper& locationAdjacencies) const
{
	// Our land off this continent.
	std::set<std::string> ownThere;
	for (const auto& location: country.getLocations())
		if (!regionManager.locationIsInRegion(location->getName(), region))
			ownThere.emplace(location->getName());

	// Our subjects based off this continent count as ours for the way there, as Russia reaches its Urals past its fiefdoms. They stay
	// subjects all the same: nobody here eats them. Personal unions and trade companies aren't ours to pass through.
	for (const auto& subjectTag: country.getSubjects())
	{
		const auto& subject = getCountry(subjectTag);
		if (!subject || subject->getCapital().empty() || regionManager.locationIsInRegion(subject->getCapital(), region) ||
			 subject->getSubjectType() == "personal_union" || subject->isTradeCompany())
			continue;
		for (const auto& location: subject->getLocations())
			if (!regionManager.locationIsInRegion(location->getName(), region))
				ownThere.emplace(location->getName());
	}

	// Home is as much of it as reaches our capital overland. An exclave elsewhere carries nobody to us. Without our capital in hand
	// there's no home and nobody joins.
	std::set<std::string> home;
	if (ownThere.erase(country.getCapital()))
	{
		home.emplace(country.getCapital());
		spreadAcross(home, ownThere, locationAdjacencies);
	}
	return home;
}

bool EU5::CountryManager::touches(const std::string& locationName, const std::set<std::string>& area, const mappers::CoastalMapper& locationAdjacencies)
{
	return std::ranges::any_of(locationAdjacencies.getAdjacencies(locationName), [&area](const auto& neighbor) {
		return area.contains(neighbor);
	});
}

void EU5::CountryManager::spreadAcross(std::set<std::string>& reached, std::set<std::string>& area, const mappers::CoastalMapper& locationAdjacencies)
{
	// Start from whatever of the area touches what's reached, then walk on through the area.
	std::queue<std::string> frontier;
	for (const auto& locationName: area)
		if (touches(locationName, reached, locationAdjacencies))
			frontier.emplace(locationName);
	while (!frontier.empty())
	{
		const auto locationName = frontier.front();
		frontier.pop();
		if (!area.erase(locationName))
			continue; // reached already
		reached.emplace(locationName);
		for (const auto& neighbor: locationAdjacencies.getAdjacencies(locationName))
			if (area.contains(neighbor))
				frontier.emplace(neighbor);
	}
}

bool EU5::CountryManager::absorbCandidatesTouchingHome(Country& country,
	 const std::vector<std::shared_ptr<Country>>& candidates,
	 std::set<std::string>& home,
	 const ProvinceManager& provinceManager,
	 const mappers::CoastalMapper& locationAdjacencies,
	 ColonialCleanupTally& tally) const
{
	const auto touchesHome = [&home, &locationAdjacencies](const auto& location) {
		return touches(location->getName(), home, locationAdjacencies);
	};

	auto joined = false;
	for (const auto& candidate: candidates)
	{
		// One already eaten, or no longer ours, is skipped.
		if (candidate->getLocations().empty() || candidate->getOverlord() != country.getTag())
			continue;
		if (!std::ranges::any_of(candidate->getLocations(), touchesHome))
			continue;
		for (const auto& location: candidate->getLocations())
			home.emplace(location->getName());
		eatCountry(country, *candidate, provinceManager);
		++tally.absorbed;
		joined = true;
	}
	return joined;
}

int EU5::CountryManager::sumHoldings(const std::map<std::string, int>& held)
{
	auto total = 0;
	for (const auto& count: held | std::views::values)
		total += count;
	return total;
}

bool EU5::CountryManager::isFragment(const std::map<std::string, int>& held, const std::map<std::string, int>& stateSizes)
{
	// A fragment holds less than half of the state most of its land is in.
	if (held.empty())
		return false;
	std::pair<std::string, int> mainState;
	for (const auto& [state, count]: held)
		if (count > mainState.second)
			mainState = {state, count};
	const auto& size = stateSizes.find(mainState.first);
	return size != stateSizes.end() && sumHoldings(held) * 2 < size->second;
}

void EU5::CountryManager::mergeStateFragments(const std::map<std::string, std::vector<std::string>>& locationStates,
	 const std::map<std::string, int>& stateSizes,
	 const ProvinceManager& provinceManager) const
{
	auto holdings = countStateHoldings(locationStates);

	std::vector<std::shared_ptr<Country>> fragments;
	for (const auto& [tag, country]: countries)
		if (isFragment(holdings[tag], stateSizes))
			fragments.emplace_back(country);
	std::ranges::sort(fragments, [&holdings](const auto& a, const auto& b) {
		const auto sizeA = sumHoldings(holdings[a->getTag()]);
		const auto sizeB = sumHoldings(holdings[b->getTag()]);
		if (sizeA != sizeB)
			return sizeA < sizeB;
		return a->getTag() < b->getTag();
	});

	// Smallest first. Whoever grew past half a state by eating one is no fragment anymore.
	auto merged = 0;
	for (const auto& fragment: fragments)
	{
		if (fragment->getLocations().empty() || !isFragment(holdings[fragment->getTag()], stateSizes))
			continue;
		const auto& best = pickFragmentHost(*fragment, holdings);
		if (!best)
			continue;

		for (const auto& [state, count]: holdings[fragment->getTag()])
			holdings[best->getTag()][state] += count;
		holdings[fragment->getTag()].clear();
		eatCountry(*best, *fragment, provinceManager);
		++merged;
	}
	Log(LogLevel::Info) << "<> " << merged << " countries holding less than half a state joined a neighbor.";
}

std::map<std::string, std::map<std::string, int>> EU5::CountryManager::countStateHoldings(
	 const std::map<std::string, std::vector<std::string>>& locationStates) const
{
	// How much of which state everyone holds, in Vic3 provinces.
	std::map<std::string, std::map<std::string, int>> holdings;
	for (const auto& [tag, country]: countries)
		for (const auto& location: country->getLocations())
			if (const auto& states = locationStates.find(location->getName()); states != locationStates.end())
				for (const auto& state: states->second)
					++holdings[tag][state];
	return holdings;
}

std::shared_ptr<EU5::Country> EU5::CountryManager::pickFragmentHost(const Country& fragment,
	 const std::map<std::string, std::map<std::string, int>>& holdings) const
{
	const auto& fragmentStates = holdings.at(fragment.getTag());

	std::shared_ptr<Country> best;
	std::tuple<bool, bool, int, int> bestScore; // independent, our people, our share of the state, size.
	for (const auto& [tag, candidate]: countries)
	{
		if (tag == fragment.getTag() || candidate->getLocations().empty() || !holdings.contains(tag))
			continue;
		const auto shared = countSharedProvinces(holdings.at(tag), fragmentStates);
		if (shared == 0)
			continue; // not a neighbor.

		if (!mayHostFragment(tag, *candidate, fragment))
			continue;

		const std::tuple score{candidate->getOverlord().empty(),
			 candidate->getPrimaryCulture() == fragment.getPrimaryCulture(),
			 shared,
			 static_cast<int>(candidate->getLocations().size())};
		if (!best || score > bestScore)
		{
			best = candidate;
			bestScore = score;
		}
	}
	return best;
}

int EU5::CountryManager::countSharedProvinces(const std::map<std::string, int>& candidateStates, const std::map<std::string, int>& fragmentStates)
{
	auto shared = 0;
	for (const auto& [state, count]: candidateStates)
		if (fragmentStates.contains(state))
			shared += count;
	return shared;
}

bool EU5::CountryManager::mayHostFragment(const std::string& tag, const Country& candidate, const Country& fragment)
{
	// Our faith alone won't do: a catholic imperial city would go to France.
	if (fragment.getOverlord().empty())
		return candidate.getPrimaryCulture() == fragment.getPrimaryCulture();
	return candidate.getOverlord() == fragment.getOverlord() || tag == fragment.getOverlord();
}

void EU5::CountryManager::filterDeadNations(const Configuration::DEADCORES removeType, const ProvinceManager& provinceManager)
{
	// Nations without locations or cores are dead by definition as they can't be resurrected. DUMMY, pirates and mercenaries
	// go the same way. Those eaten are remembered, for those who still speak of them, and the dead are kept aside: a culture left with
	// no nation of its own may yet go by a dead one's name.
	for (const auto& country: countries | std::views::values)
		if (country->getAssimilatorID())
			assimilatorIDs.emplace(country->getID(), *country->getAssimilatorID());
	auto counter = countries.size();
	std::map<std::string, std::shared_ptr<Country>> survivingCountries;
	for (const auto& [tag, country]: countries)
		if (!country->getLocations().empty() || country->hasCores())
			survivingCountries.emplace(tag, country);
		else
			deadCountries.emplace(tag, country);
	countries.swap(survivingCountries);
	Log(LogLevel::Info) << "<> " << counter - countries.size() << " empty nations disposed, " << countries.size() << " remain.";

	// Landless ones become releasables, unless we're told otherwise.
	if (removeType != Configuration::DEADCORES::LeaveAll)
		disposeLandlessNations(removeType, provinceManager);

	std::map<int, std::shared_ptr<Country>> survivingCountriesByID;
	for (const auto& country: countries | std::views::values)
		survivingCountriesByID.emplace(country->getID(), country);
	countriesByID.swap(survivingCountriesByID);
}

void EU5::CountryManager::disposeLandlessNations(const Configuration::DEADCORES removeType, const ProvinceManager& provinceManager)
{
	const auto counter = countries.size();
	std::map<std::string, std::shared_ptr<Country>> survivingCountries;
	for (const auto& [tag, country]: countries)
		if (!country->getLocations().empty() || (removeType == Configuration::DEADCORES::DeadCores && cultureSurvivesInCores(*country, provinceManager)))
			survivingCountries.emplace(tag, country);
		else
			deadCountries.emplace(tag, country);
	countries.swap(survivingCountries);
	Log(LogLevel::Info) << "<> " << counter - countries.size() << (removeType == Configuration::DEADCORES::DeadCores ? " dead" : "")
							  << " landless nations disposed, " << countries.size() << " remain.";
}

bool EU5::CountryManager::cultureSurvivesInCores(const Country& country, const ProvinceManager& provinceManager) const
{
	// A landless country may yet rise again where its people live, under someone who isn't them.
	for (const auto& coreID: country.getCoreLocationIDs())
	{
		const auto& location = provinceManager.getSeenLocationByID(coreID);
		if (!location || location->getOwnerTag().empty())
			continue;
		const auto total = location->getPopulation();
		if (total <= 0)
			continue;
		auto ours = 0.0;
		for (const auto& pop: location->getPops())
			if (pop.getCulture() == country.getPrimaryCulture() && std::isfinite(pop.getSize()) && pop.getSize() > 0)
				ours += pop.getSize();
		if (ours / total < 0.5)
			continue;
		if (const auto& owner = getCountry(location->getOwnerTag()); owner && owner->getPrimaryCulture() != country.getPrimaryCulture())
			return true;
	}
	return false;
}
