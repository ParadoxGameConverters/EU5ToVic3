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
	int toReturn = 0;
	for (const auto& [law, value]: laws)
		if (country.getProcessedData().laws.contains(law))
			toReturn += value;

	for (const auto& [region, value]: capitalRegions)
	{
		if (country.getProcessedData().capitalStateName.empty())
			break;
		if (clayManager.stateIsInRegion(country.getProcessedData().capitalStateName, region))
		{
			toReturn += value;
			break;
		}
	}
	if (gp > 0 && country.getSourceCountry() && country.getSourceCountry()->isGP())
		toReturn += gp;
	if (notGP > 0 && country.getSourceCountry() && !country.getSourceCountry()->isGP())
		toReturn += notGP;
	if (!values.empty() && country.getSourceCountry())
		for (const auto& leaning: country.getSourceCountry()->getSocietalValueLeanings())
			if (values.contains(leaning))
				toReturn += values.at(leaning);
	// TODO: EU5 - hremperor and cemperor, once the HRE and the Middle Kingdom (international organizations) are parsed.

	return toReturn;
}
