#ifndef TECH_CONVERSION_HELPERS_H
#define TECH_CONVERSION_HELPERS_H
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace V3
{
// EU5 has advances, not tech levels. A country researches a handful of advances in the time an EU4 country took to research a level, so
// we count this many age-weighted advances as one EU4 tech: in tech scores here, and in Country's westernization, which counts how many
// techs behind the world leader a country is. With 3, a 1337 start gives about 120 westernized, 1390 unrecognized and 55 decentralized
// landed countries.
constexpr double ADVANCES_PER_TECH = 3.0;

// EU5 has six ages, traditions to revolutions. Only a country in the last of them gets its full tech percentile, see PoliticalManager::setupTech.
constexpr double EU5_AGES = 6.0;

class Country;
class TechValues
{
  public:
	explicit TechValues(const std::map<std::string, std::shared_ptr<Country>>& countries);

	[[nodiscard]] static bool isValidCountryForTechConversion(const Country& country);
	[[nodiscard]] double getProductionTechPercentile(const std::string& tag) const;
	[[nodiscard]] double getMilitaryTechPercentile(const std::string& tag) const;
	[[nodiscard]] double getSocietyTechPercentile(const std::string& tag) const;

  private:
	[[nodiscard]] static double getScoreBonus(const Country& country);
	[[nodiscard]] static double getCountryProductionTech(const Country& country);
	[[nodiscard]] static double getCountryMilitaryTech(const Country& country);
	[[nodiscard]] static double getCountrySocietyTech(const Country& country);

	void gatherScores(const std::map<std::string, std::shared_ptr<Country>>& countries);
	void calculateOrders();
	[[nodiscard]] static std::vector<std::string> sortMap(const std::map<std::string, double>& theMap);

	std::map<std::string, double> productionScores;
	std::map<std::string, double> militaryScores;
	std::map<std::string, double> societyScores;
	std::vector<std::string> productionOrder;
	std::vector<std::string> militaryOrder;
	std::vector<std::string> societyOrder;
};
} // namespace V3

#endif // TECH_CONVERSION_HELPERS_H