#ifndef POWER_BLOC_MAPPER_H
#define POWER_BLOC_MAPPER_H
#include "Color.h"
#include "Date.h"
#include "Parser.h"
#include "PowerBlocIdentity.h"
#include <filesystem>
#include <map>
#include <optional>

/* power_blocs.txt: which EU5 governments lead which power bloc identities, what each identity gets besides its primary principle (that
 * one comes from the game), what blocs are called, and how the Holy Roman Empire becomes one. See the file for details.
 */

namespace mappers
{
class PowerBlocMapper: commonItems::parser
{
  public:
	PowerBlocMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] bool isGreatPowersOnly() const { return greatPowersOnly; }
	[[nodiscard]] std::optional<std::string> getIdentity(const std::string& government) const;
	[[nodiscard]] std::optional<std::string> getDLCPrinciple(const std::string& identity) const;
	[[nodiscard]] std::string getName(const std::string& identity, int pick) const;

	[[nodiscard]] const auto& getHREIdentity(const bool decentralized) const { return decentralized ? hreDecentralizedIdentity : hreIdentity; }
	[[nodiscard]] const auto& getHREDLCPrinciple(const bool decentralized) const { return decentralized ? hreDecentralizedDLCPrinciple : hreDLCPrinciple; }
	[[nodiscard]] const auto& getHREColor() const { return hreColor; }
	[[nodiscard]] const auto& getHREFounded() const { return hreFounded; }
	[[nodiscard]] const auto& getHREName() const { return hreName; }

  private:
	void registerKeys();

	commonItems::parser linkParser;
	commonItems::parser hreParser;
	std::vector<std::string> linkGovernments;
	std::string linkIdentity;

	bool greatPowersOnly = false;
	std::map<std::string, std::string> governmentIdentities;
	std::map<std::string, PowerBlocIdentity> identities;
	std::string fallbackName;

	std::string hreIdentity;
	std::string hreDLCPrinciple;
	std::string hreDecentralizedIdentity;
	std::string hreDecentralizedDLCPrinciple;
	commonItems::Color hreColor;
	date hreFounded;
	std::string hreName;
};
} // namespace mappers

#endif // POWER_BLOC_MAPPER_H
