#ifndef EU5_DYNASTY_H
#define EU5_DYNASTY_H
#include "Parser.h"

/* A dynasty in dynasty_manager={ database={ 1={ key=bjalbo_atten_dynasty name=bjalbo_atten_dynasty home=51 head=12 ... } } }.
 * The name is (usually) a localization key. Home is a location ID.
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
	[[nodiscard]] const auto& getKey() const { return key; }
	[[nodiscard]] const auto& getName() const { return name; }

  private:
	void registerKeys();

	int dynastyID = 0;
	std::string key;
	std::string name;
};
} // namespace EU5

#endif // EU5_DYNASTY_H
