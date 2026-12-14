#ifndef ECON_DEFINES_LOADER_H
#define ECON_DEFINES_LOADER_H
#include "Parser.h"

namespace V3
{
class EconDefinesLoader: commonItems::parser
{
  public:
	EconDefinesLoader() = default;

	void loadEconDefines(const std::filesystem::path& filePath);
	[[nodiscard]] const auto& getGlobalCP() const { return globalCP; }
	[[nodiscard]] const auto& getCentralizedPopRatio() const { return centralizedPopRatio; }
	[[nodiscard]] const auto& getMeanCivlevel() const { return meanCivlevel; }
	[[nodiscard]] const auto& getStateTraitStrength() const { return stateTraitStrength; }
	[[nodiscard]] const auto& getPacketFactor() const { return packetFactor; }
	[[nodiscard]] const auto& getIncorporatedModifier() const { return incorpModifier; }
	[[nodiscard]] const auto& getMinDevPerPop() const { return minDevPerPop; }
	[[nodiscard]] const auto& getMaxDevPerPop() const { return maxDevPerPop; }
	[[nodiscard]] const auto& getReferencePopulation() const { return referencePopulation; }
	[[nodiscard]] const auto& getMaxEmploymentRatio() const { return maxEmploymentRatio; }
	[[nodiscard]] const auto& getWeeklyWageRate() const { return weeklyWageRate; }
	[[nodiscard]] const auto& getTaxPerThousand() const { return taxPerThousand; }
	[[nodiscard]] const auto& getUnincorporatedTaxFactor() const { return unincorporatedTaxFactor; }
	[[nodiscard]] const auto& getWealthTaxStep() const { return wealthTaxStep; }
	[[nodiscard]] const auto& getBudgetMargin() const { return budgetMargin; }
	[[nodiscard]] const auto& getSchoolsPerUniversity() const { return schoolsPerUniversity; }
	[[nodiscard]] const auto& getMaxUniversitiesPerState() const { return maxUniversitiesPerState; }
	[[nodiscard]] const auto& getMaxTreasuryYears() const { return maxTreasuryYears; }
	[[nodiscard]] const auto& getPrestigePerEU5Prestige() const { return prestigePerEU5Prestige; }

  private:
	void registerKeys();

	int globalCP = 0;
	double centralizedPopRatio = 0;
	double meanCivlevel = 0;
	double stateTraitStrength = 0;
	double packetFactor = 0;
	double incorpModifier = 0.0;
	double minDevPerPop = 0.0;
	double maxDevPerPop = 1.0;

	// Stability, see EconomyManager::capWorkforce and EconomyManager::balanceTreasuries.
	double referencePopulation = 0;		  // people the global construction points are meant for. 0 = don't scale by population.
	double maxEmploymentRatio = 0.65;	  // share of a substate's working adults our buildings may employ.
	double weeklyWageRate = 400;			  // £ a week for 10 000 laborers (wage_weight 1).
	double taxPerThousand = 2;				  // £ a week the treasury collects per 1 000 incorporated people of low wealth.
	double unincorporatedTaxFactor = 0.5; // unincorporated people pay this much of that.
	double wealthTaxStep = 0.25;			  // each starting wealth step above low adds this much to taxes.
	double budgetMargin = 0.1;				  // projected expenses may use up at most (1 - margin) of projected income.

	// Universities, see EconomyManager::foundUniversities.
	double schoolsPerUniversity = 2; // EU5 school levels (universities, madrasas, confucian schools...) for one Vic3 university level.
	int maxUniversitiesPerState = 3; // no state gets more university levels than this.

	// What EU5 leaves in the coffers and the history books, see EconomyManager::inheritTreasuriesAndPrestige.
	double maxTreasuryYears = 1;			  // EU5 gold less loans (or more loans than gold) counts for at most this many years of income.
	double prestigePerEU5Prestige = 0.5; // Vic3 prestige, at first, for a point of EU5 prestige.
};
} // namespace V3
#endif // ECON_DEFINES_LOADER_H