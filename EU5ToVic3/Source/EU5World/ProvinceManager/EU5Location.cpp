#include "EU5Location.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <cmath>
#include <numeric>

EU5::Location::Location(int theLocationID, std::string theLocationName): locID(theLocationID), name(std::move(theLocationName))
{
}

void EU5::Location::parseData(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Location::registerKeys()
{
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = commonItems::getInt(theStream);
	});
	registerKeyword("controller", [this](std::istream& theStream) {
		controllerID = commonItems::getInt(theStream);
	});
	registerKeyword("development", [this](std::istream& theStream) {
		development = commonItems::getDouble(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("dialect", [this](std::istream& theStream) {
		dialect = commonItems::getString(theStream);
	});
	registerKeyword("rank", [this](std::istream& theStream) {
		rank = commonItems::getString(theStream);
	});
	registerKeyword("cores", [this](std::istream& theStream) {
		const auto& coreList = commonItems::getInts(theStream);
		coreIDs.insert(coreList.begin(), coreList.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double EU5::Location::getPopulation() const
{
	// We're only counting sane pops here. Negative and NaN sizes are garbage and will be dropped (with a warning) when we process
	// the pops for real, so they don't get to tip the scales in weight calculations either.
	return std::accumulate(pops.begin(), pops.end(), 0.0, [](double sum, const auto& pop) {
		if (std::isfinite(pop.getSize()) && pop.getSize() > 0)
			return sum + pop.getSize();
		return sum;
	});
}

double EU5::Location::getLocationWeight() const
{
	// Location weight is used to determine chunk ownership and substate weights. EU5 has actual people, so we're using them.
	// Should a location be empty (wasteland, or a save without pops), we fall back to development.
	if (const auto population = getPopulation(); population > 0)
		return population;
	if (std::isfinite(development) && development > 0)
		return development;
	return 0;
}
