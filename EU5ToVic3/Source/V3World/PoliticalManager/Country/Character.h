#ifndef V3_CHARACTER_H
#define V3_CHARACTER_H
#include "Date.h"
#include <map>
#include <set>
#include <string>

/* A Vic3 character made from an EU5 ruler, heir, general, admiral or explorer. EU5 names are localization keys (name_magnus, bjalbo_atten_dynasty) that
 * EU5 localizes in all its languages, so we keep the keys and bring the localizations along for whatever Vic3 doesn't know.
 */

namespace EU5
{
class Character;
class CultureLoader;
class ReligionLoader;
class EU5LocalizationLoader;
} // namespace EU5
namespace mappers
{
class CharacterTraitMapper;
class CultureMapper;
class ReligionMapper;
} // namespace mappers
namespace V3
{
class ClayManager;
struct Character
{
	Character() = default;
	explicit Character(const EU5::Character& character,
		 const mappers::CharacterTraitMapper& characterTraitMapper,
		 float ageShift,
		 const ClayManager& clayManager,
		 mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const EU5::EU5LocalizationLoader& eu5LocLoader,
		 const std::string& capitalStateName,
		 const std::string& tag,
		 const date& conversionDate,
		 bool asCommander = false); // rulers and heirs leading troops stay rulers and heirs.

	// Vic3 knows commander_rank_1 through commander_rank_5 (and ruler ranks we don't hand out). Anything else is an error in the log.
	[[nodiscard]] static std::string makeCommanderRank(int rank);

	std::string firstName; // KEY
	std::string lastName;  // KEY
	bool ruler = false;
	bool heir = false;
	bool igLeader = false; // leads interestGroup
	bool admiral = false;
	bool general = false;
	std::string commanderRank; // key!
	bool married = false;		// set from outside.
	bool female = false;

	int age = 0;			 // if unchanged, won't get exported.
	std::string culture;	 // culture = cu:culture !
	std::string religion; // religion = rel:religion !
	date birthDate;
	std::string interestGroup;
	std::set<std::string> traits;
	std::map<std::string, std::map<std::string, std::string>> localizations; // key -> language -> text

  private:
	void convertName(const EU5::Character& character, const EU5::EU5LocalizationLoader& eu5LocLoader);
	void convertLeadership(const EU5::Character& character);
	void convertAge(const EU5::Character& character, float ageShift, const date& conversionDate);
	void convertTraits(const EU5::Character& character, const mappers::CharacterTraitMapper& characterTraitMapper, bool asCommander);
	void addGratisTraits(const EU5::Character& character, const mappers::CharacterTraitMapper& characterTraitMapper);
	[[nodiscard]] bool isCharacterDryAndIncompetent(const EU5::Character& character) const;
	[[nodiscard]] bool isCommanderSemiDryAndHyperCompetent(const EU5::Character& character) const;
	[[nodiscard]] bool isCharacterSemiDryAndOld() const;
	void addLocalization(const std::string& key, const EU5::EU5LocalizationLoader& eu5LocLoader);
};
} // namespace V3

#endif // V3_CHARACTER_H
