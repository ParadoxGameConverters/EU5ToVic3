#ifndef POPULATION_SETUP_MAPPER_H
#define POPULATION_SETUP_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

namespace mappers
{
class PopulationSetupMapper: commonItems::parser
{
  public:
	PopulationSetupMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::string getWealthEffectForDevelopment(double relativeDevelopment) const; // 1 is the world average
	[[nodiscard]] std::string getLiteracyEffectForLiteracy(double literacy) const;

  private:
	void registerKeys();
	[[nodiscard]] static std::string pickEffect(const std::map<double, std::string>& steps, double value);

	std::map<double, std::string> literacySteps;
	std::map<double, std::string> wealthSteps;
};
} // namespace mappers

#endif // POPULATION_SETUP_MAPPER_H
