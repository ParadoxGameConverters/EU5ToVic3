#include "Emblem.h"
#include "Color.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "StringUtils.h"
#include <sstream>

std::optional<std::string> EU5::readCoAColor(std::istream& theStream)
{
	commonItems::parser::getNextTokenWithoutMatching(theStream); // equals sign
	auto token = commonItems::parser::getNextTokenWithoutMatching(theStream);
	if (!token)
		return std::nullopt;
	token = commonItems::remQuotes(*token);

	if (*token == "list")
	{
		commonItems::parser::getNextTokenWithoutMatching(theStream); // the list name. We don't do templates.
		return std::nullopt;
	}
	if (*token == "rgb" || *token == "hsv" || *token == "HSV" || *token == "hsv360" || *token == "hex")
	{
		// Dynamic coats (CK3 exports and such) spell their colors out. Let commonItems do the math.
		const auto components = commonItems::stringOfItem(theStream).getString();
		try
		{
			std::stringstream colorStream("= " + *token + " " + components);
			const auto color = commonItems::Color::Factory().getColor(colorStream);
			const auto [r, g, b] = color.getRgbComponents();
			return "rgb { " + std::to_string(r) + " " + std::to_string(g) + " " + std::to_string(b) + " }";
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Coat of arms color " << *token << " " << components << " is broken: " << e.what();
			return std::nullopt;
		}
	}

	// A name (color1 = "red") or a reference to the coat's own colors (color1 = color2). A reference means whatever that color is in the
	// coat drawing it, which a sub can change: sub = { parent = "sub_border_roundelly" color1 = "red_mid" } turns the parent's red border
	// red_mid. So we can't resolve it here; see Emblem.h.
	return *token;
}

EU5::Emblem::Emblem(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Emblem::registerKeys()
{
	registerKeyword("texture", [this](std::istream& theStream) {
		const auto value = commonItems::getString(theStream);
		if (value == "list")
			commonItems::parser::getNextTokenWithoutMatching(theStream); // texture = list "charge". A template, not a texture.
		else
			texture = value;
	});
	registerRegex(R"(color\d)", [this](const std::string& colorKey, std::istream& theStream) {
		if (const auto& color = readCoAColor(theStream); color)
			colors[colorKey] = *color;
	});
	registerKeyword("mask", [this](std::istream& theStream) {
		mask = commonItems::getInts(theStream);
	});
	registerKeyword("instance", [this](std::istream& theStream) {
		instances.emplace_back(EmblemInstance(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
