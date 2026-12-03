#include "InternationalOrganization.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>
#include <sstream>

EU5::InternationalOrganization::InternationalOrganization(std::istream& theStream, const int theID): organizationID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	statusParser.clearRegisteredKeywords();
	lawsParser.clearRegisteredKeywords();
}

void EU5::InternationalOrganization::registerKeys()
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("leader", [this](std::istream& theStream) {
		leaderID = commonItems::getInt(theStream);
	});
	registerKeyword("all_members", [this](std::istream& theStream) {
		memberIDs = commonItems::getInts(theStream);
	});
	registerKeyword("creation_date", [this](std::istream& theStream) {
		creationDate = date(commonItems::getString(theStream));
	});
	registerKeyword("countries_with_special_status_v2", [this](std::istream& theStream) {
		statusParser.parseStream(theStream);
	});
	registerKeyword("implemented_laws", [this](std::istream& theStream) {
		lawsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	statusParser.registerRegex(commonItems::catchallRegex, [this](const std::string& status, std::istream& theStream) {
		// emperor={ 2161 } elector={ 2156 1811 } primas_germaniae={ }
		const auto& ids = commonItems::getInts(theStream);
		auto& statusIDs = specialStatusIDs[status];
		statusIDs.insert(statusIDs.end(), ids.begin(), ids.end());
	});

	lawsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& law, std::istream& theStream) {
		// imperial_voting_law={ date=1333.4.1 days=730 object=free_electorate_policy }
		std::string policy;
		parser policyParser;
		policyParser.registerKeyword("object", [&policy](std::istream& theStream) {
			policy = commonItems::getString(theStream);
		});
		policyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		// A law that's no block (golden_bull=7) would have the parser eat whatever comes next.
		const auto lawItem = commonItems::stringOfItem(theStream).getString();
		if (lawItem.find('{') == std::string::npos)
			return;
		auto lawStream = std::stringstream(lawItem);
		policyParser.parseStream(lawStream);
		if (!policy.empty())
			laws[law] = policy;
	});
}

bool EU5::InternationalOrganization::hasPolicy(const std::string& policy) const
{
	return std::ranges::any_of(laws | std::views::values, [&policy](const auto& implemented) {
		return implemented == policy;
	});
}

std::set<std::string> EU5::InternationalOrganization::getCountriesWithStatus(const std::string& status) const
{
	if (specialStatuses.contains(status))
		return specialStatuses.at(status);
	return {};
}
