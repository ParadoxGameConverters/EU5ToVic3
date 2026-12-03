#include "CoatOfArms.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::CoatOfArms::CoatOfArms(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CoatOfArms::registerKeys()
{
	registerKeyword("pattern", [this](std::istream& theStream) {
		const auto value = commonItems::getString(theStream);
		if (value == "list")
			commonItems::parser::getNextTokenWithoutMatching(theStream); // pattern = list "simple". A template, not a pattern.
		else
			pattern = value;
	});
	registerRegex(R"(color\d)", [this](const std::string& colorKey, std::istream& theStream) {
		if (const auto& color = readCoAColor(theStream); color)
			colors[colorKey] = *color;
	});
	registerKeyword("textured_emblem", [this](std::istream& theStream) {
		texturedEmblems.emplace_back(Emblem(theStream));
	});
	registerKeyword("colored_emblem", [this](std::istream& theStream) {
		coloredEmblems.emplace_back(Emblem(theStream));
	});
	registerKeyword("sub", [this](std::istream& theStream) {
		subs.emplace_back(std::make_shared<CoatOfArms>(theStream)); // A bit of recursion is good for the soul.
	});
	registerKeyword("instance", [this](std::istream& theStream) {
		instances.emplace_back(EmblemInstance(theStream));
	});
	registerKeyword("parent", [this](std::istream& theStream) {
		parent = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
