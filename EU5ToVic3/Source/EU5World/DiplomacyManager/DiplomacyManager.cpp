#include "DiplomacyManager.h"
#include "CommonRegexes.h"
#include "CountryManager/CountryManager.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::DiplomacyManager::loadDiplomacy(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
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
		// Per-country diplomatic state. We want rivals_2={ list={ { country=X } } } and nothing else.
		const auto ourID = std::stoi(countryID);
		parser rivalParser;
		rivalParser.registerKeyword("country", [this, ourID](std::istream& theStream) {
			rivalIDs[ourID].emplace(commonItems::getInt(theStream));
		});
		rivalParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

		parser listParser;
		listParser.registerKeyword("list", [&rivalParser](std::istream& theStream) {
			for (const auto& blob: commonItems::blobList(theStream).getBlobs())
			{
				auto blobStream = std::stringstream(blob);
				rivalParser.parseStream(blobStream);
			}
		});
		listParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

		parser countryParser;
		countryParser.registerKeyword("rivals_2", [&listParser](std::istream& theStream) {
			listParser.parseStream(theStream);
		});
		countryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		countryParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::DiplomacyManager::linkCountries(const CountryManager& countryManager)
{
	auto counter = 0;
	auto brokenCounter = 0;

	std::vector<Agreement> linkedAgreements;
	for (auto& agreement: agreements)
	{
		const auto& first = countryManager.getCountry(*agreement.getFirstID());
		const auto& second = countryManager.getCountry(*agreement.getSecondID());
		if (!first || !second)
		{
			Log(LogLevel::Warning) << "Agreement " << agreement.getAgreementType() << " between " << *agreement.getFirstID() << " and " << *agreement.getSecondID()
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

	auto rivalCounter = 0;
	for (const auto& [countryID, theRivalIDs]: rivalIDs)
	{
		const auto& country = countryManager.getCountry(countryID);
		if (!country)
		{
			Log(LogLevel::Warning) << "Country " << countryID << " has rivals but doesn't exist itself. Ignoring.";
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
				Log(LogLevel::Warning) << country->getTag() << " is rivaling country " << rivalID << " which doesn't exist. Ignoring.";
		}
	}

	Log(LogLevel::Info) << "<> " << counter << " agreements and " << rivalCounter << " rivalries updated, " << brokenCounter << " agreements dropped.";
}
