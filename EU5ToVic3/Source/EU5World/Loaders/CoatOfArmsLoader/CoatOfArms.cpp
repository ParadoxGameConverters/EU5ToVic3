#include "CoatOfArms.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::CoatOfArms::CoatOfArms(std::istream& theStream, const std::string& description)
{
	registerKeys(description);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CoatOfArms::registerKeys(const std::string& description)
{
	registerKeyword("pattern", [this](std::istream& theStream) {
		const auto value = commonItems::getString(theStream);
		// Random coats (00_random_countries.txt, 00_random_dynasties.txt) don't name a pattern but a template list to draw one from:
		// pattern = list "simple", where "simple" is a weighted list of patterns in template_lists/pattern_lists.txt. The game rolls it at
		// runtime; we don't do templates, so the coat stays without a pattern, and FlagCrafter gives a top-level one its fallback.
		if (value == "list")
			commonItems::parser::getNextTokenWithoutMatching(theStream); // the list name
		else
			pattern = value;
	});
	registerRegex(R"(color\d)", [this, &description](const std::string& colorKey, std::istream& theStream) {
		if (const auto& color = readCoAColor(theStream, description); color)
			colors[colorKey] = *color;
	});
	registerKeyword("textured_emblem", [this, &description](std::istream& theStream) {
		texturedEmblems.emplace_back(Emblem(theStream, description));
	});
	registerKeyword("colored_emblem", [this, &description](std::istream& theStream) {
		coloredEmblems.emplace_back(Emblem(theStream, description));
	});
	registerKeyword("sub", [this, &description](std::istream& theStream) {
		subs.emplace_back(std::make_shared<CoatOfArms>(theStream, description)); // A bit of recursion is good for the soul.
	});
	registerKeyword("instance", [this](std::istream& theStream) {
		instances.emplace_back(EmblemInstance(theStream));
	});
	registerKeyword("parent", [this](std::istream& theStream) {
		parent = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
