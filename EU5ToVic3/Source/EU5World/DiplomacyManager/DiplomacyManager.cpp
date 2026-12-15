#include "DiplomacyManager.h"
#include "CommonRegexes.h"
#include "CountryManager/CountryManager.h"
#include "InternationalOrganizationManager/InternationalOrganizationManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <cmath>
#include <regex>
#include <sstream>

namespace
{
// EU5's defines (loading_screen/common/defines/00_defines.txt): TRUCE_YEARS = 5, SCALED_TRUCE_YEARS = 10. Same as EU4, in months.
constexpr int TRUCE_MONTHS = 60;
constexpr int SCALED_TRUCE_MONTHS = 120;
} // namespace

void EU5::DiplomacyManager::loadDiplomacy(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	countryParser.clearRegisteredKeywords();
	rivalsParser.clearRegisteredKeywords();
	rivalParser.clearRegisteredKeywords();
	relationsParser.clearRegisteredKeywords();
	relationParser.clearRegisteredKeywords();
}

void EU5::DiplomacyManager::registerKeys()
{
	registerRegex(R"(dependency|scripted_mutual|scripted_oneway|royal_marriage)", [this](const std::string& agreementClass, std::istream& theStream) {
		const Agreement newAgreement(theStream, agreementClass);
		if (!newAgreement.getFirstID() || !newAgreement.getSecondID())
		{
			Log(LogLevel::Warning) << "Broken " << agreementClass << " agreement is missing a party. Ignoring.";
			return;
		}
		agreements.emplace_back(newAgreement);
	});
	registerRegex(commonItems::integerRegex, [this](const std::string& countryID, std::istream& theStream) {
		// Per-country diplomatic state. We want rivals_2={ list={ { country=X } } }, truces in relations={ X={ ... } }, and nothing else.
		currentCountryID = std::stoi(countryID);
		countryParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	countryParser.registerKeyword("rivals_2", [this](std::istream& theStream) {
		rivalsParser.parseStream(theStream);
	});
	countryParser.registerKeyword("relations", [this](std::istream& theStream) {
		relationsParser.parseStream(theStream);
	});
	countryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	rivalsParser.registerKeyword("list", [this](std::istream& theStream) {
		// list={ { country=1141 date=1337.4.1 } { ... } } - blobs.
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			rivalParser.parseStream(blobStream);
		}
	});
	rivalsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	rivalParser.registerKeyword("country", [this](std::istream& theStream) {
		rivalIDs[currentCountryID].emplace(commonItems::getInt(theStream));
	});
	rivalParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	relationsParser.registerRegex(commonItems::integerRegex, [this](const std::string& targetID, std::istream& theStream) {
		currentTruce = false;
		currentTruceEnd.reset();
		currentLastWar.reset();
		currentWarScore = 0;
		relationParser.parseStream(theStream);
		storeTruce(std::stoi(targetID));
	});
	relationsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	relationParser.registerKeyword("truce", [this](std::istream& theStream) {
		// None of our saves has a truce, so we take either shape: truce=1340.1.1 is the day it ends, anything else only says there is one.
		currentTruce = true;
		const commonItems::stringOfItem truce(theStream);
		if (const auto& truceEnd = truce.getScalar(); truceEnd && std::regex_match(*truceEnd, std::regex(R"(\d+\.\d+\.\d+)")))
			currentTruceEnd = date(*truceEnd);
	});
	relationParser.registerKeyword("last_war", [this](std::istream& theStream) {
		currentLastWar = date(commonItems::getString(theStream));
	});
	relationParser.registerKeyword("war_score", [this](std::istream& theStream) {
		currentWarScore = commonItems::getDouble(theStream);
	});
	relationParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::DiplomacyManager::storeTruce(const int targetID)
{
	if (!currentTruce)
		return;
	if (currentTruceEnd)
	{
		truceIDs[currentCountryID][targetID] = *currentTruceEnd;
		return;
	}
	if (!currentLastWar)
	{
		Log(LogLevel::Warning) << "Country " << currentCountryID << " has a truce with " << targetID << " but no war to go with it. Ignoring.";
		return;
	}
	auto truceEnd = *currentLastWar;
	truceEnd.ChangeByMonths(TRUCE_MONTHS + static_cast<int>(std::round(SCALED_TRUCE_MONTHS * std::abs(currentWarScore) / 100.0)));
	truceIDs[currentCountryID][targetID] = truceEnd;
}

void EU5::DiplomacyManager::linkCountries(const CountryManager& countryManager)
{
	const auto agreementCounter = linkAgreements(countryManager);
	const auto rivalCounter = linkRivals(countryManager);
	const auto truceCounter = linkTruces(countryManager);
	Log(LogLevel::Info) << "<> " << agreementCounter << " agreements, " << rivalCounter << " rivalries and " << truceCounter << " truces updated.";
}

int EU5::DiplomacyManager::linkAgreements(const CountryManager& countryManager)
{
	auto counter = 0;
	auto brokenCounter = 0;

	std::vector<Agreement> linkedAgreements;
	for (auto& agreement: agreements)
	{
		const auto& firstID = agreement.getFirstID();
		const auto& secondID = agreement.getSecondID();
		if (!firstID || !secondID)
		{
			// Made-up agreements, like unions, come with tags and no IDs. There's nothing to link.
			linkedAgreements.emplace_back(agreement);
			continue;
		}
		const auto& first = countryManager.getCountry(*firstID);
		const auto& second = countryManager.getCountry(*secondID);
		if (!first || !second)
		{
			Log(LogLevel::Debug) << "Agreement " << agreement.getAgreementType() << " between " << *firstID << " and " << *secondID
										<< " points to a country that doesn't exist. Dropping it.";
			++brokenCounter;
			continue;
		}
		agreement.setFirstTag(first->getTag());
		agreement.setSecondTag(second->getTag());
		linkedAgreements.emplace_back(agreement);
		++counter;
	}
	agreements.swap(linkedAgreements);
	if (brokenCounter > 0)
		Log(LogLevel::Warning) << brokenCounter << " agreements point to countries that don't exist. Dropped them.";
	return counter;
}

int EU5::DiplomacyManager::linkRivals(const CountryManager& countryManager)
{
	auto rivalCounter = 0;
	auto brokenRivalCounter = 0;
	for (const auto& [countryID, theRivalIDs]: rivalIDs)
	{
		const auto& country = countryManager.getCountry(countryID);
		if (!country)
		{
			Log(LogLevel::Debug) << "Country " << countryID << " has rivals but doesn't exist itself. Ignoring.";
			brokenRivalCounter += static_cast<int>(theRivalIDs.size());
			continue;
		}
		for (const auto& rivalID: theRivalIDs)
		{
			if (const auto& rival = countryManager.getCountry(rivalID); rival)
			{
				rivals[country->getTag()].emplace(rival->getTag());
				++rivalCounter;
			}
			else
			{
				Log(LogLevel::Debug) << country->getTag() << " is rivaling country " << rivalID << " which doesn't exist. Ignoring.";
				++brokenRivalCounter;
			}
		}
	}
	if (brokenRivalCounter > 0)
		Log(LogLevel::Warning) << brokenRivalCounter << " rivalries point to countries that don't exist. Dropped them.";
	return rivalCounter;
}

int EU5::DiplomacyManager::linkTruces(const CountryManager& countryManager)
{
	auto truceCounter = 0;
	for (const auto& [countryID, theTruces]: truceIDs)
	{
		const auto& country = countryManager.getCountry(countryID);
		if (!country)
			continue; // The dead keep no truces.
		for (const auto& [targetID, truceEnd]: theTruces)
			if (const auto& target = countryManager.getCountry(targetID); target)
			{
				truces[country->getTag()][target->getTag()] = truceEnd;
				++truceCounter;
			}
	}
	return truceCounter;
}

void EU5::DiplomacyManager::retagCountry(const std::string& oldTag, const std::string& newTag)
{
	for (auto& agreement: agreements)
	{
		if (agreement.getFirstTag() == oldTag)
			agreement.setFirstTag(newTag);
		if (agreement.getSecondTag() == oldTag)
			agreement.setSecondTag(newTag);
	}
}

void EU5::DiplomacyManager::importUnions(const InternationalOrganizationManager& organizationManager)
{
	// Personal unions: the senior partner is the overlord of everyone else in the union.
	auto unionCounter = 0;
	for (const auto& personalUnion: organizationManager.getOrganizations("union"))
	{
		const auto& senior = personalUnion->getLeader();
		if (senior.empty())
		{
			Log(LogLevel::Warning) << "Union " << personalUnion->getID() << " has no senior partner. Dissolving it.";
			continue;
		}
		for (const auto& junior: personalUnion->getMembers())
		{
			if (junior == senior)
				continue;
			agreements.emplace_back(Agreement("union", "personal_union", senior, junior, personalUnion->getCreationDate()));
			++unionCounter;
		}
	}

	// Marriage unions have no senior: two (or more) crowns married into one another, standing together in defensive wars. Everyone with
	// everyone.
	auto marriageCounter = 0;
	for (const auto& marriageUnion: organizationManager.getOrganizations("marriage_union"))
	{
		const auto& members = marriageUnion->getMembers();
		for (auto first = members.begin(); first != members.end(); ++first)
			for (auto second = std::next(first); second != members.end(); ++second)
			{
				agreements.emplace_back(Agreement("union", "marriage_union", *first, *second, marriageUnion->getCreationDate()));
				++marriageCounter;
			}
	}

	Log(LogLevel::Info) << "<> " << unionCounter << " personal union subjects and " << marriageCounter << " marriage union pairs imported.";
}
