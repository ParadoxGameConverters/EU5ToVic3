#include "AIStrategyMapping.h"
#include "ClayManager/ClayManager.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "ParserHelpers.h"
#include "PoliticalManager/Country/Country.h"

mappers::AIStrategyMapping::AIStrategyMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::AIStrategyMapping::registerKeys()
{
	registerKeyword("laws", [this](std::istream& theStream) {
		lawsParser.parseStream(theStream);
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		capitalParser.parseStream(theStream);
	});
	registerKeyword("gp", [this](std::istream& theStream) {
		gp = commonItems::getInt(theStream);
	});
	registerKeyword("not_gp", [this](std::istream& theStream) {
		notGP = commonItems::getInt(theStream);
	});
	registerKeyword("hremperor", [this](std::istream& theStream) {
		hremperor = commonItems::getInt(theStream);
	});
	registerKeyword("cemperor", [this](std::istream& theStream) {
		cemperor = commonItems::getInt(theStream);
	});
	registerKeyword("values", [this](std::istream& theStream) {
		valuesParser.parseStream(theStream);
	});
	registerKeyword("override", [this](std::istream& theStream) {
		override = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	lawsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& lawName, std::istream& theStream) {
		laws.emplace(lawName, commonItems::getInt(theStream));
	});

	capitalParser.registerRegex(commonItems::catchallRegex, [this](const std::string& regionName, std::istream& theStream) {
		capitalRegions.emplace(regionName, commonItems::getInt(theStream));
	});

	valuesParser.registerRegex(commonItems::catchallRegex, [this](const std::string& leaning, std::istream& theStream) {
		values.emplace(leaning, commonItems::getInt(theStream));
	});
}

int mappers::AIStrategyMapping::matchStrategy(const V3::Country& country, const V3::ClayManager& clayManager) const
{
	return lawScore(country) + capitalScore(country, clayManager) + standingScore(country) + societalValueScore(country);
}

int mappers::AIStrategyMapping::lawScore(const V3::Country& country) const
{
	int score = 0;
	for (const auto& [law, value]: laws)
		if (country.getProcessedData().laws.contains(law))
			score += value;
	return score;
}

int mappers::AIStrategyMapping::capitalScore(const V3::Country& country, const V3::ClayManager& clayManager) const
{
	// Only the first region (in key order) holding the capital counts.
	const auto& capitalState = country.getProcessedData().capitalStateName;
	if (capitalState.empty())
		return 0;
	for (const auto& [region, value]: capitalRegions)
		if (clayManager.stateIsInRegion(capitalState, region))
			return value;
	return 0;
}

int mappers::AIStrategyMapping::standingScore(const V3::Country& country) const
{
	// Great power or not, and the two emperor titles.
	const auto& sourceCountry = country.getSourceCountry();
	if (!sourceCountry)
		return 0;

	int score = 0;
	if (gp && sourceCountry->isGP())
		score += *gp;
	if (notGP && !sourceCountry->isGP())
		score += *notGP;
	if (hremperor && sourceCountry->isHREmperor())
		score += *hremperor;
	if (cemperor && sourceCountry->isCelestialEmperor())
		score += *cemperor;
	return score;
}

int mappers::AIStrategyMapping::societalValueScore(const V3::Country& country) const
{
	if (values.empty() || !country.getSourceCountry())
		return 0;

	int score = 0;
	for (const auto& leaning: country.getSourceCountry()->getSocietalValueLeanings())
		if (const auto& valueItr = values.find(leaning); valueItr != values.end())
			score += valueItr->second;
	return score;
}
