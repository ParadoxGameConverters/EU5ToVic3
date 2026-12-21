#ifndef POWER_BLOC_IDENTITY_H
#define POWER_BLOC_IDENTITY_H
#include "Parser.h"

/* What power_blocs.txt says of a bloc identity: the principle only Sphere of Influence owners get, and the names to pick from. */

namespace mappers
{
class PowerBlocIdentity: commonItems::parser
{
  public:
	PowerBlocIdentity() = default;
	explicit PowerBlocIdentity(std::istream& theStream);

	[[nodiscard]] const auto& getDLCPrinciple() const { return dlcPrinciple; }
	[[nodiscard]] const auto& getNames() const { return names; }

  private:
	void registerKeys();

	std::string dlcPrinciple;
	std::vector<std::string> names;
};
} // namespace mappers

#endif // POWER_BLOC_IDENTITY_H
