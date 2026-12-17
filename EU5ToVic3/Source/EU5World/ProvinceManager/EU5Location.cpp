#include "EU5Location.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <charconv>
#include <cmath>
#include <numeric>

namespace
{
// Reads a save field that should hold a numeric ID (owner, controller, culture, religion) and says whether it really does.
// The whole string must be a number: "12" gives 12, while "", "abc" and "12abc" give nullopt. Unlike std::stoi it never
// throws and never accepts a number with junk after it.
// A garbled value thus becomes "none" (no owner, no culture...) rather than some wrong country or culture.
std::optional<int> parseID(const std::string& theString)
{
	int theID = 0;
	const auto* const end = theString.data() + theString.size();
	if (const auto [ptr, ec] = std::from_chars(theString.data(), end, theID); ec == std::errc() && ptr == end)
		return theID;
	return std::nullopt;
}
} // namespace

EU5::Location::Location(int theLocationID, std::string theLocationName): locID(theLocationID), name(std::move(theLocationName))
{
}

void EU5::Location::parseData(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	populationParser.clearRegisteredKeywords();
}

void EU5::Location::registerKeys()
{
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("controller", [this](std::istream& theStream) {
		controllerID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("development", [this](std::istream& theStream) {
		development = commonItems::getDouble(theStream);
	});
	registerKeyword("control", [this](std::istream& theStream) {
		control = commonItems::getDouble(theStream);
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
	registerKeyword("raw_material", [this](std::istream& theStream) {
		rawMaterial = commonItems::getString(theStream);
	});
	registerKeyword("cores", [this](std::istream& theStream) {
		const auto& coreList = commonItems::getInts(theStream);
		coreIDs.insert(coreList.begin(), coreList.end());
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		cultureID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religionID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("population", [this](std::istream& theStream) {
		// population={ pop_stats={...} last_culture={...} pops={ 0 1 2 } } - we only want the IDs, the stats are derived from pops.
		populationParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	populationParser.registerKeyword("pops", [this](std::istream& theStream) {
		const auto& popList = commonItems::getLlongs(theStream);
		popIDs.insert(popIDs.end(), popList.begin(), popList.end());
	});
	populationParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::Location::retagCountry(const std::string& oldTag, const std::string& newTag)
{
	if (ownerTag == oldTag)
		ownerTag = newTag;
	if (controllerTag == oldTag)
		controllerTag = newTag;
	for (auto* holders: {&cores, &capitals})
		if (holders->erase(oldTag))
			holders->emplace(newTag);
}

void EU5::Location::addBuilding(const std::string& theBuilding, const int theLevel)
{
	buildingLevels[theBuilding] += theLevel;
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
