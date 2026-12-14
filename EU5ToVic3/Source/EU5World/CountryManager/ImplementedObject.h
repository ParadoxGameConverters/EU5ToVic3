#ifndef EU5_IMPLEMENTED_OBJECT_H
#define EU5_IMPLEMENTED_OBJECT_H
#include "Parser.h"
#include <optional>

/* Whatever a country or an international organization has implemented - a reform, a privilege, the policy of a law - sits in the
 * save with the day it was implemented on:
 *		{ date=1333.4.1 days=730 object=alsno_stadga }
 * The object is all we're after.
 */

namespace EU5
{
class ImplementedObject: commonItems::parser
{
  public:
	explicit ImplementedObject(std::istream& theStream);

	[[nodiscard]] const auto& getObject() const { return object; }

  private:
	void registerKeys();

	std::optional<std::string> object;
};
} // namespace EU5

#endif // EU5_IMPLEMENTED_OBJECT_H
