#include "EU5War.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

EU5::War::War(std::istream& theStream, const long long theID): warID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	// Participants come in whatever order the game likes, so we pull the primaries to the front.
	if (originalAttacker)
		enlist(attackerIDs, *originalAttacker, true);
	if (originalDefender)
		enlist(defenderIDs, *originalDefender, true);
}

void EU5::War::registerKeys()
{
	registerKeyword("all", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			parseParticipant(blobStream);
		}
	});
	registerKeyword("original_attacker", [this](std::istream& theStream) {
		originalAttacker = commonItems::getInt(theStream);
	});
	registerKeyword("original_attacker_target", [this](std::istream& theStream) {
		originalDefender = commonItems::getInt(theStream);
	});
	registerKeyword("war_name", [this](std::istream& theStream) {
		// Either war_name=SCALIGER_WAR_NAME or war_name={ name=CRUSADE_WAR_NAME ... }
		const auto warNameItem = commonItems::stringOfItem(theStream).getString();
		if (warNameItem.find('{') == std::string::npos)
		{
			auto nameStream = std::stringstream(warNameItem);
			name = commonItems::getString(nameStream);
			return;
		}
		auto nameStream = std::stringstream(warNameItem);
		parser nameParser;
		nameParser.registerKeyword("name", [this](std::istream& theStream) {
			name = commonItems::getString(theStream);
		});
		nameParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		nameParser.parseStream(nameStream);
	});
	registerKeyword("start_date", [this](std::istream& theStream) {
		startDate = date(commonItems::getString(theStream));
	});
	registerRegex(R"(take_\w+|defend_\w+|\w*superiority|blockade_\w+)", [this](const std::string& unused, std::istream& theStream) {
		parser goalParser;
		goalParser.registerKeyword("casus_belli", [this](std::istream& theStream) {
			casusBelli = commonItems::getString(theStream);
		});
		goalParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		goalParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::War::parseParticipant(std::istream& theStream)
{
	// { country=234 all_history={ { request={ side=Attacker ... } } } status=Active }
	std::optional<int> countryID;
	std::string side;
	std::string status;

	parser requestParser;
	requestParser.registerKeyword("side", [&side](std::istream& theStream) {
		const auto theSide = commonItems::getString(theStream);
		if (side.empty())
			side = theSide; // First request is the one that brought them in.
	});
	requestParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	parser historyParser;
	historyParser.registerKeyword("request", [&requestParser](std::istream& theStream) {
		requestParser.parseStream(theStream);
	});
	historyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	parser participantParser;
	participantParser.registerKeyword("country", [&countryID](std::istream& theStream) {
		countryID = commonItems::getInt(theStream);
	});
	participantParser.registerKeyword("status", [&status](std::istream& theStream) {
		status = commonItems::getString(theStream);
	});
	participantParser.registerKeyword("all_history", [&historyParser](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			historyParser.parseStream(blobStream);
		}
	});
	participantParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	participantParser.parseStream(theStream);

	// Those who left the war, or never had a side, don't get to fight in Vic3.
	if (!countryID || (!status.empty() && status != "Active"))
		return;
	if (side == "Attacker")
		enlist(attackerIDs, *countryID, false);
	else if (side == "Defender")
		enlist(defenderIDs, *countryID, false);
}

void EU5::War::enlist(std::vector<int>& theSide, const int countryID, const bool primary) const
{
	if (const auto& itr = std::ranges::find(theSide, countryID); itr != theSide.end())
	{
		if (!primary)
			return;
		theSide.erase(itr);
	}
	if (primary)
		theSide.insert(theSide.begin(), countryID);
	else
		theSide.emplace_back(countryID);
}
