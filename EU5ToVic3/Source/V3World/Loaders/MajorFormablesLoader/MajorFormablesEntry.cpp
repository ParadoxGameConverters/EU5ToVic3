#include "MajorFormablesEntry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

V3::MajorFormablesEntry::MajorFormablesEntry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::MajorFormablesEntry::registerKeys()
{
	registerKeyword("possible", [this](std::istream& theStream) {
		possible = commonItems::stringOfItem(theStream).getString();
	});
	registerKeyword("geographic_region", [this](std::istream& theStream) {
		geographicRegion = commonItems::getString(theStream);
	});
	registerKeyword("use_culture_states", [this](std::istream& theStream) {
		useCultureStates = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("states", [this](std::istream& theStream) {
		for (const auto& state: commonItems::getStrings(theStream))
			states.emplace(state);
	});
	registerKeyword("is_major_formation", [this](std::istream& theStream) {
		const auto value = commonItems::getString(theStream);
		major = value == "yes";
		stanzas.emplace_back("is_major_formation = " + value);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& stanzaKey, std::istream& theStream) {
		stanzas.emplace_back(stanzaKey + " " + commonItems::stringOfItem(theStream).getString());
	});
}

std::string V3::MajorFormablesEntry::getAlteredPossible() const
{
	if (addedCultures.empty())
		return possible;

	static const std::string cultureCheck = "country_has_primary_culture";
	const auto first = possible.find(cultureCheck);
	if (first == std::string::npos || possible.find(cultureCheck, first + cultureCheck.size()) == std::string::npos)
		return possible;

	std::string added;
	for (const auto& culture: addedCultures)
		added += cultureCheck + " = cu:" + culture + "\n";
	auto altered = possible;
	altered.insert(first, added);
	return altered;
}
