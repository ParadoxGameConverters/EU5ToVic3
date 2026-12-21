#ifndef SUBJECT_TYPE_LOADER_H
#define SUBJECT_TYPE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <set>

/* Vic3's subject types (common/subject_types), by the name of their pact: subject_type_puppet is the puppet of history's
 * create_diplomatic_pact = { type = puppet }. We want to know which there are, and which may start diplomatic plays of their own.
 */

namespace V3
{
class SubjectTypeLoader: commonItems::parser
{
  public:
	SubjectTypeLoader() = default;
	void loadSubjectTypes(const commonItems::ModFilesystem& modFS);
	void loadSubjectTypes(std::istream& theStream);

	[[nodiscard]] const auto& getSubjectTypes() const { return subjectTypes; }
	[[nodiscard]] bool isSubjectType(const std::string& type) const { return subjectTypes.contains(type); }
	[[nodiscard]] bool canStartOwnDiplomaticPlays(const std::string& type) const { return typesStartingPlays.contains(type); }

  private:
	void registerKeys();

	commonItems::parser subjectTypeParser;
	bool startsPlays = false;
	std::set<std::string> subjectTypes;
	std::set<std::string> typesStartingPlays;
};
} // namespace V3

#endif // SUBJECT_TYPE_LOADER_H
