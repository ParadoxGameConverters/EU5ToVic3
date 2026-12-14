#ifndef EU5_NAMED_TARGET_H
#define EU5_NAMED_TARGET_H
#include "Parser.h"

/* What an agreement is about, from its named_targets={ } list:
 *		{ flag=subject_type target={ type=subject_type object=vassal } }
 *		{ flag=scripted_relation_type target={ type=relation_type object=alliance } }
 *		{ flag=first target={ type=char identity=66 } }
 * The flag says what the target is, and the object names it where it has a name.
 */

namespace EU5
{
class NamedTarget: commonItems::parser
{
  public:
	explicit NamedTarget(std::istream& theStream);

	[[nodiscard]] const auto& getFlag() const { return flag; }
	[[nodiscard]] const auto& getObject() const { return object; }

  private:
	void registerKeys();

	parser targetParser;

	std::string flag;
	std::string object;
};
} // namespace EU5

#endif // EU5_NAMED_TARGET_H
