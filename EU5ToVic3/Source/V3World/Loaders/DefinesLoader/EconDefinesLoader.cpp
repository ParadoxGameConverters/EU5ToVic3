#include "EconDefinesLoader.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

void V3::EconDefinesLoader::loadEconDefines(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
}

void V3::EconDefinesLoader::registerKeys()
{
	registerKeyword("global_construction_points", [this](std::istream& theStream) {
		globalCP = commonItems::getInt(theStream);
	});
	registerKeyword("centralized_population_ratio", [this](std::istream& theStream) {
		centralizedPopRatio = commonItems::getDouble(theStream);
	});
	registerKeyword("mean_civlevel", [this](std::istream& theStream) {
		meanCivlevel = commonItems::getDouble(theStream);
	});
	registerKeyword("state_trait_strength", [this](std::istream& theStream) {
		stateTraitStrength = commonItems::getDouble(theStream);
	});
	registerKeyword("packet_factor", [this](std::istream& theStream) {
		packetFactor = commonItems::getDouble(theStream);
	});
	registerKeyword("unincorporated_penalty", [this](std::istream& theStream) {
		incorpModifier = commonItems::getDouble(theStream);
	});
	registerKeyword("min_dev_per_pop", [this](std::istream& theStream) {
		minDevPerPop = commonItems::getDouble(theStream);
	});
	registerKeyword("max_dev_per_pop", [this](std::istream& theStream) {
		maxDevPerPop = commonItems::getDouble(theStream);
	});
	registerKeyword("reference_population", [this](std::istream& theStream) {
		referencePopulation = commonItems::getDouble(theStream);
	});
	registerKeyword("max_employment_ratio", [this](std::istream& theStream) {
		maxEmploymentRatio = commonItems::getDouble(theStream);
	});
	registerKeyword("weekly_wage_rate", [this](std::istream& theStream) {
		weeklyWageRate = commonItems::getDouble(theStream);
	});
	registerKeyword("tax_per_thousand", [this](std::istream& theStream) {
		taxPerThousand = commonItems::getDouble(theStream);
	});
	registerKeyword("unincorporated_tax_factor", [this](std::istream& theStream) {
		unincorporatedTaxFactor = commonItems::getDouble(theStream);
	});
	registerKeyword("wealth_tax_step", [this](std::istream& theStream) {
		wealthTaxStep = commonItems::getDouble(theStream);
	});
	registerKeyword("budget_margin", [this](std::istream& theStream) {
		budgetMargin = commonItems::getDouble(theStream);
	});
	registerKeyword("schools_per_university", [this](std::istream& theStream) {
		schoolsPerUniversity = commonItems::getDouble(theStream);
	});
	registerKeyword("max_universities_per_state", [this](std::istream& theStream) {
		maxUniversitiesPerState = commonItems::getInt(theStream);
	});
	registerKeyword("max_treasury_years", [this](std::istream& theStream) {
		maxTreasuryYears = commonItems::getDouble(theStream);
	});
	registerKeyword("prestige_per_eu5_prestige", [this](std::istream& theStream) {
		prestigePerEU5Prestige = commonItems::getDouble(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
