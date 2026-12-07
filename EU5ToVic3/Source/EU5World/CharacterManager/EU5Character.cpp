#include "EU5Character.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <sstream>

EU5::Character::Character(std::istream& theStream, const int theID): characterID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Character::registerKeys()
{
	registerKeyword("first_name", [this](std::istream& theStream) {
		// Most names are plain. Ones a player renamed come as a block: first_name={ name="name_laleh" key={ Custom_Name=Gaybo } }.
		commonItems::parser nameParser;
		nameParser.registerKeyword("name", [this](std::istream& theStream) {
			firstName = commonItems::getString(theStream);
		});
		nameParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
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
		// roles={ { type=ADMIRAL start=1810.10.9 end=1820.8.20 days=3606 } { type=GENERAL start=1820.12.18 } }
		// Only a role without an end is held today. A general who is also an explorer leads armies.
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::string type;
			auto over = false;
			parser roleParser;
			roleParser.registerKeyword("type", [&type](std::istream& theStream) {
				type = commonItems::getString(theStream);
			});
			roleParser.registerKeyword("end", [&over](std::istream& theStream) {
				commonItems::ignoreItem("unused", theStream);
				over = true;
			});
			roleParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			auto blobStream = std::stringstream(blob);
			roleParser.parseStream(blobStream);
			if (over)
				continue;
			if (type == "GENERAL")
				commanderRole = "general";
			else if (type == "ADMIRAL" && commanderRole != "general")
				commanderRole = "admiral";
			else if (type == "EXPLORER" && commanderRole.empty())
				commanderRole = "explorer";
		}
	});
	registerKeyword("death_data", [this](std::istream& theStream) {
		commonItems::ignoreItem("unused", theStream);
		dead = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
