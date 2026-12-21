#ifndef SUBJECT_TYPE_H
#define SUBJECT_TYPE_H
#include "Parser.h"

/* One of Vic3's subject types (common/subject_types). All we read is whether its subjects may start diplomatic plays of their own. */

namespace V3
{
class SubjectType: commonItems::parser
{
  public:
	SubjectType() = default;
	explicit SubjectType(std::istream& theStream);

	[[nodiscard]] bool canStartOwnDiplomaticPlays() const { return startsPlays; }

  private:
	void registerKeys();

	bool startsPlays = false;
};
} // namespace V3

#endif // SUBJECT_TYPE_H
