#include "EU5Character.h"
#include "CharacterRole.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <sstream>

EU5::Character::Character(std::istream& theStream, const int theID): characterID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	nameParser.clearRegisteredKeywords();
}

void EU5::Character::registerKeys()
{
	registerKeyword("first_name", [this](std::istream& theStream) {
		// Most names are plain: first_name=name_laleh. Ones a player renamed come as a block:
		// first_name={ name="name_laleh" key={ Custom_Name=Gaybo } }. The block is read by nameParser's keys, and a plain name is
		// what the parser found instead of a block: the parser's scalar.
		nameParser.parseStream(theStream);
		if (nameParser.foundScalar())
			firstName = *nameParser.getScalar();
	});
	registerKeyword("country", [this](std::istream& theStream) {
		countryID = commonItems::getInt(theStream);
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		cultureID = commonItems::getInt(theStream);
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religionID = commonItems::getInt(theStream);
	});
	registerKeyword("dynasty", [this](std::istream& theStream) {
		dynastyID = commonItems::getInt(theStream);
	});
	registerKeyword("birth_date", [this](std::istream& theStream) {
		birthDate = date(commonItems::getString(theStream));
	});
	registerKeyword("adm", [this](std::istream& theStream) {
		adm = commonItems::getDouble(theStream);
	});
	registerKeyword("dip", [this](std::istream& theStream) {
		dip = commonItems::getDouble(theStream);
	});
	registerKeyword("mil", [this](std::istream& theStream) {
		mil = commonItems::getDouble(theStream);
	});
	registerKeyword("female", [this](std::istream& theStream) {
		female = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("traits", [this](std::istream& theStream) {
		for (const auto& trait: commonItems::getStrings(theStream))
			traits.emplace(trait);
	});
	registerKeyword("roles", [this](std::istream& theStream) {
		parseRoles(theStream);
	});
	registerKeyword("death_data", [this](std::istream& theStream) {
		commonItems::ignoreItem("unused", theStream);
		dead = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	nameParser.registerKeyword("name", [this](std::istream& theStream) {
		firstName = commonItems::getString(theStream);
	});
	nameParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::Character::parseRoles(std::istream& theStream)
{
	// Of the roles held today, a general outranks an admiral and an admiral an explorer: a general who is also an explorer leads armies.
	for (const auto& blob: commonItems::blobList(theStream).getBlobs())
	{
		auto blobStream = std::stringstream(blob);
		const CharacterRole role(blobStream);
		if (role.hasEnded())
			continue; // Held once, not anymore.
		if (role.getType() == "GENERAL")
			commanderRole = "general";
		else if (role.getType() == "ADMIRAL" && commanderRole != "general")
			commanderRole = "admiral";
		else if (role.getType() == "EXPLORER" && commanderRole.empty())
			commanderRole = "explorer";
	}
}
