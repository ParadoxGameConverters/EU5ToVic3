#ifndef EU5_CHARACTER_MANAGER_H
#define EU5_CHARACTER_MANAGER_H
#include "EU5Character.h"
#include "Parser.h"
#include <map>

namespace EU5
{
class CultureManager;
class ReligionManager;
class DynastyManager;
class CharacterManager: commonItems::parser
{
  public:
	CharacterManager() = default;

	void loadCharacters(std::istream& theStream);
	void linkCultures(const CultureManager& cultureManager) const;
	void linkReligions(const ReligionManager& religionManager) const;
	void linkDynasties(const DynastyManager& dynastyManager) const;

	[[nodiscard]] const auto& getCharacters() const { return characters; }
	[[nodiscard]] std::shared_ptr<Character> getCharacter(int theID) const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<int, std::shared_ptr<Character>> characters;
};
} // namespace EU5

#endif // EU5_CHARACTER_MANAGER_H
