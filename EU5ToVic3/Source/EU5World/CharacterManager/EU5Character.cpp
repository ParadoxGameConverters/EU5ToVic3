#include "EU5Character.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::Character::Character(std::istream& theStream, const int theID): characterID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Character::registerKeys()
{
	registerKeyword("first_name", [this](std::istream& theStream) {
		firstName = commonItems::getString(theStream);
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
	registerKeyword("death_data", [this](std::istream& theStream) {
		commonItems::ignoreItem("unused", theStream);
		dead = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
