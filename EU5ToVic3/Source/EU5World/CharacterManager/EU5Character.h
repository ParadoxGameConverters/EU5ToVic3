#ifndef EU5_CHARACTER_H
#define EU5_CHARACTER_H
#include "Date.h"
#include "Parser.h"
#include <optional>
#include <set>

/* A character in character_db={ database={ 12={ country=3 first_name=name_magnus culture=1851 religion=12 dynasty=1 ... } } }.
 * Country, culture, religion and dynasty are IDs. first_name is a localization key (name_magnus), and we leave it as such.
 * Dead characters carry a death_data block; we keep them around anyway as countries may still point at them.
 *
 * We care for these as rulers, heirs and consorts, and as commanders: roles={ { type=GENERAL start=1820.12.18 } } is a general
 * right now, while a role with an end= has ended. Explorers are commanders at sea. Cabinet seats and rebel leads we leave alone.
 */

namespace EU5
{
class Character: commonItems::parser
{
  public:
	Character() = default;
	Character(std::istream& theStream, int theID);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] auto getID() const { return characterID; }
	[[nodiscard]] const auto& getFirstName() const { return firstName; }
	[[nodiscard]] const auto& getCountryID() const { return countryID; }
	[[nodiscard]] const auto& getCultureID() const { return cultureID; }
	[[nodiscard]] const auto& getReligionID() const { return religionID; }
	[[nodiscard]] const auto& getDynastyID() const { return dynastyID; }
	[[nodiscard]] const auto& getBirthDate() const { return birthDate; }
	[[nodiscard]] auto getADM() const { return adm; }
	[[nodiscard]] auto getDIP() const { return dip; }
	[[nodiscard]] auto getMIL() const { return mil; }
	[[nodiscard]] auto isFemale() const { return female; }
	[[nodiscard]] auto isDead() const { return dead; }
	[[nodiscard]] const auto& getTraits() const { return traits; }
	[[nodiscard]] const auto& getCommanderRole() const { return commanderRole; } // general, admiral, explorer or nothing.

	// linked data
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] const auto& getDynastyName() const { return dynastyName; }

	void setCulture(const std::string& theCulture) { culture = theCulture; }
	void setReligion(const std::string& theReligion) { religion = theReligion; }
	void setDynastyName(const std::string& theDynastyName) { dynastyName = theDynastyName; }

  private:
	void registerKeys();
	void parseRoles(std::istream& theStream);

	parser nameParser;

	int characterID = 0;
	std::string firstName;
	std::optional<int> countryID;
	std::optional<int> cultureID;
	std::optional<int> religionID;
	std::optional<int> dynastyID;
	date birthDate;
	double adm = 0; // These can be fractional.
	double dip = 0;
	double mil = 0;
	bool female = false;
	bool dead = false;
	std::set<std::string> traits;
	std::string commanderRole;

	std::string culture;
	std::string religion;
	std::string dynastyName;
};
} // namespace EU5

#endif // EU5_CHARACTER_H
