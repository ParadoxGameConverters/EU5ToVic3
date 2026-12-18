#include "EU5War.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "WarParticipant.h"
#include <algorithm>

namespace
{
// A war goal is keyed by its type: those in in_game/common/wargoals/readme.txt, and destroy_army, which the Japanese war goals use
// (sengoku_wargoal in an 1826 save).
constexpr auto warGoalTypes = R"(take_\w+|defend_capital|\w*superiority|enforce_military_access|independence|destroy_army)";
} // namespace

EU5::War::War(std::istream& theStream, const long long theID): warID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearAllRegisteredKeywords();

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
		// Either war_name=SCALIGER_WAR_NAME or war_name={ name=CRUSADE_WAR_NAME ... }. The block is read by nameParser's keys, and a
		// plain name is what the parser found instead of a block, its scalar.
		nameParser.parseStream(theStream);
		if (nameParser.foundScalar())
			name = *nameParser.getScalar();
	});
	registerKeyword("start_date", [this](std::istream& theStream) {
		startDate = date(commonItems::getString(theStream));
	});
	registerKeyword("revolt", [this](std::istream& theStream) {
		revolt = commonItems::getString(theStream) == "yes";
	});
	registerRegex(warGoalTypes, [this](const std::string& unused, std::istream& theStream) {
		goalParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	nameParser.registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	nameParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	goalParser.registerKeyword("casus_belli", [this](std::istream& theStream) {
		casusBelli = commonItems::getString(theStream);
	});
	goalParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::War::clearAllRegisteredKeywords()
{
	clearRegisteredKeywords();
	nameParser.clearRegisteredKeywords();
	goalParser.clearRegisteredKeywords();
}

void EU5::War::parseParticipant(std::istream& theStream)
{
	// Those who left the war, or never had a side, don't get to fight in Vic3.
	const WarParticipant participant(theStream);
	if (!participant.getCountryID() || !participant.isActive())
		return;
	if (participant.getSide() == "Attacker")
		enlist(attackerIDs, *participant.getCountryID(), false);
	else if (participant.getSide() == "Defender")
		enlist(defenderIDs, *participant.getCountryID(), false);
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
