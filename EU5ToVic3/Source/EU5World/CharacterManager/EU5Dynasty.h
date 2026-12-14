#ifndef EU5_DYNASTY_H
#define EU5_DYNASTY_H
#include "Parser.h"

/* A dynasty in dynasty_manager={ database={ 1={ key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty home=51 head=12 ... } } }.
 * The key says which dynasty this is, the name is the localization key of what it's called, which depends on dynasty_name_type: 20={ key=lancaster_dynasty
 * name=lancaster dynasty_name_type=location } is named after a location, 12={ key=canute_dynasty name=name_canute dynasty_name_type=descendant } after a first
 * name. Often the two are the same (key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty). Home is a location ID.
 */

namespace EU5
{
class Dynasty: commonItems::parser
{
  public:
	Dynasty() = default;
	Dynasty(std::istream& theStream, int theID);

	[[nodiscard]] bool foundScalar() const { return commonItems::parser::foundScalar(); } // Was it a lone value (123=none) where the block should be?
	[[nodiscard]] const auto& getScalar() const { return commonItems::parser::getScalar(); }

	[[nodiscard]] auto getID() const { return dynastyID; }
	[[nodiscard]] const auto& getKey() const { return key; }	  // canute_dynasty
	[[nodiscard]] const auto& getName() const { return name; } // name_canute, or the key if the save has no name.

  private:
	void registerKeys();

	int dynastyID = 0;
	std::string key;
	std::string name;
};
} // namespace EU5

#endif // EU5_DYNASTY_H
