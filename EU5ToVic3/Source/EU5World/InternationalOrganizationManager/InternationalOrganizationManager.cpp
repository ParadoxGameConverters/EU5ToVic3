#include "InternationalOrganizationManager.h"
#include "CharacterManager/EU5Character.h"
#include "CommonRegexes.h"
#include "CountryManager/CountryManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void EU5::InternationalOrganizationManager::loadOrganizations(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void EU5::InternationalOrganizationManager::registerKeys()
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& organizationID, std::istream& theStream) {
		// Disbanded organizations may linger as 123=none.
		const auto suspiciousItem = commonItems::stringOfItem(theStream).getString();
		if (suspiciousItem.find('{') == std::string::npos)
			return;
		auto organizationStream = std::stringstream(suspiciousItem);
		const auto newOrganization = std::make_shared<InternationalOrganization>(organizationStream, std::stoi(organizationID));
		if (newOrganization->getType().empty())
		{
			Log(LogLevel::Warning) << "International organization " << organizationID << " has no type. Ignoring it.";
			return;
		}
		organizations.emplace(newOrganization->getID(), newOrganization);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::InternationalOrganizationManager::linkCountries(const CountryManager& countryManager)
{
	auto counter = 0;
	auto brokenCounter = 0;

	for (const auto& [organizationID, organization]: organizations)
	{
		std::set<std::string> members;
		for (const auto& memberID: organization->getMemberIDs())
			if (const auto& country = countryManager.getCountry(memberID); country)
				members.emplace(country->getTag());
			else
				++brokenCounter; // Dead members of sects and patriarchates are a dime a dozen. Not worth a line each.
		organization->setMembers(members);

		std::map<std::string, std::set<std::string>> statuses;
		for (const auto& [status, countryIDs]: organization->getSpecialStatusIDs())
			for (const auto& countryID: countryIDs)
				if (const auto& country = countryManager.getCountry(countryID); country)
					statuses[status].emplace(country->getTag());
		organization->setSpecialStatuses(statuses);

		if (const auto& leaderID = organization->getLeaderID(); leaderID)
		{
			if (const auto& leader = countryManager.getCountry(*leaderID); leader)
				organization->setLeader(leader->getTag());
			else
				Log(LogLevel::Warning) << organization->getType() << " " << organizationID << " is led by country " << *leaderID
											  << " which doesn't exist. Leaderless it is.";
		}
		else if (organization->getType() == "union")
			organization->setLeader(determineUnionLeader(*organization, countryManager));

		++counter;
	}

	Log(LogLevel::Info) << "<> " << counter << " international organizations updated, " << brokenCounter << " references to missing members dropped.";
}

std::string EU5::InternationalOrganizationManager::determineUnionLeader(const InternationalOrganization& theUnion, const CountryManager& countryManager)
{
	// A union has no leader country in the save, only the shared ruler. That ruler belongs to one of the members: Magnus Eriksson rules both
	// Sweden and Norway, but he's Swedish (character country=3). Whoever the ruler belongs to is the senior partner.
	for (const auto& member: theUnion.getMembers())
	{
		const auto& country = countryManager.getCountry(member);
		if (!country || !country->getRuler())
			continue;
		if (const auto& rulerCountryID = country->getRuler()->getCountryID(); rulerCountryID && *rulerCountryID == country->getID())
			return member;
	}

	// The game knows who's senior, it just tends not to write it down.
	if (const auto& seniors = theUnion.getCountriesWithStatus("senior_partner"); !seniors.empty())
		return *seniors.begin();

	// Regency, a dead ruler, a ruler from a mod that's gone... Biggest fish it is.
	std::string biggest;
	size_t mostLocations = 0;
	for (const auto& member: theUnion.getMembers())
		if (const auto& country = countryManager.getCountry(member); country && (biggest.empty() || country->getOwnedLocationIDs().size() > mostLocations))
		{
			biggest = member;
			mostLocations = country->getOwnedLocationIDs().size();
		}
	if (!biggest.empty())
		Log(LogLevel::Warning) << "Union " << theUnion.getID() << " has no obvious senior partner. Going with the biggest member, " << biggest << ".";
	return biggest;
}

std::shared_ptr<EU5::InternationalOrganization> EU5::InternationalOrganizationManager::getOrganization(const std::string& type) const
{
	for (const auto& organization: organizations | std::views::values)
		if (organization->getType() == type)
			return organization;
	return nullptr;
}

std::vector<std::shared_ptr<EU5::InternationalOrganization>> EU5::InternationalOrganizationManager::getOrganizations(const std::string& type) const
{
	std::vector<std::shared_ptr<InternationalOrganization>> toReturn;
	for (const auto& organization: organizations | std::views::values)
		if (organization->getType() == type)
			toReturn.emplace_back(organization);
	return toReturn;
}
