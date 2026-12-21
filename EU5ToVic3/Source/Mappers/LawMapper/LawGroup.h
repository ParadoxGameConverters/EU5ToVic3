#ifndef LAW_GROUP_H
#define LAW_GROUP_H
#include "LawMapping.h"
#include "Parser.h"

namespace mappers
{
class LawGroup: commonItems::parser
{
  public:
	LawGroup() = default;
	explicit LawGroup(std::istream& theStream);

	[[nodiscard]] const auto& getLaws() const { return laws; }
	[[nodiscard]] auto isCoastalOnly() const { return coastalOnly; }
	[[nodiscard]] const auto& getSocialHierarchy() const { return socialHierarchy; }
	[[nodiscard]] const auto& getLiterateFallback() const { return literateFallback; }

  private:
	void registerKeys();

	std::map<std::string, LawMapping> laws;
	bool coastalOnly = false;		// the game hides the group from the landlocked.
	std::string socialHierarchy;	// the group is only for countries with this social hierarchy.
	std::string literateFallback; // what literate countries get instead of no law of the group, or one without an institution.
};
} // namespace mappers

#endif // LAW_GROUP_H