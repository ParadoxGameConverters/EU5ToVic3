#ifndef EU5_DYNASTY_MANAGER_H
#define EU5_DYNASTY_MANAGER_H
#include "EU5Dynasty.h"
#include "Parser.h"
#include <map>

namespace EU5
{
class DynastyManager: commonItems::parser
{
  public:
	DynastyManager() = default;

	void loadDynasties(std::istream& theStream);

	[[nodiscard]] const auto& getDynasties() const { return dynasties; }
	[[nodiscard]] std::shared_ptr<Dynasty> getDynasty(int theID) const;

  private:
	void registerKeys();

	parser databaseParser;

	std::map<int, std::shared_ptr<Dynasty>> dynasties;
};
} // namespace EU5

#endif // EU5_DYNASTY_MANAGER_H
