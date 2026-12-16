#include "NamedColorLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <cctype>
#include <sstream>

void EU5::NamedColorLoader::loadNamedColors(const commonItems::ModFilesystem& modFS)
{
	registerKeys();

	// Vanilla keeps them all in main_menu, but nothing stops a mod from dropping a few into in_game as well.
	for (const auto& folder: {"main_menu/common/named_colors", "in_game/common/named_colors"})
		for (const auto& file: modFS.GetAllFilesInFolder(folder))
		{
			if (file.extension() != ".txt")
				continue;
			parseFile(file);
		}

	clearRegisteredKeywords();
	colorsParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << colorFactory.getRegisteredColors().size() << " named colors loaded.";
}

void EU5::NamedColorLoader::loadNamedColors(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	colorsParser.clearRegisteredKeywords();
}

void EU5::NamedColorLoader::registerKeys()
{
	registerKeyword("colors", [this](std::istream& theStream) {
		colorsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	colorsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& colorName, std::istream& theStream) {
		try
		{
			colorFactory.addNamedColor(colorName, readColor(theStream, colorFactory));
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Named color " << colorName << " is broken (" << e.what() << "). Skipping.";
		}
	});
}

commonItems::Color EU5::NamedColorLoader::readColor(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	// Vanilla ships a dozen rgb colors with components above 255, all in main_menu/common/named_colors/02_map.txt:
	//		map_SKO = rgb { 201 19 700 }
	//		color_nestorianism = rgb { 288 108 180 } #same as in CK3
	// commonItems clamps them but warns about each one, and players can do nothing about it. So we clamp them ourselves, the same way,
	// before the factory gets to see them.
	auto colorString = commonItems::stringOfItem(theStream).getString(); // "= rgb", "= map_FRA", "= { 20 50 210 }"
	if (!colorString.ends_with('}'))
	{
		while (std::isspace(theStream.peek())) // Melted saves put the brace on the next line.
			theStream.get();
		if (theStream.peek() == '{')
			colorString += " " + commonItems::stringOfItem(theStream).getString();
	}

	if (colorString.starts_with("= rgb") && colorString.size() > 5 && (std::isspace(colorString[5]) || colorString[5] == '{'))
	{
		std::stringstream componentStream(colorString.substr(5));
		const auto components = commonItems::getDoubles(componentStream);
		if (components.size() == 3)
		{
			std::stringstream clampedColor;
			clampedColor << "= rgb {";
			for (const auto component: components)
				clampedColor << ' ' << std::clamp(static_cast<int>(component), 0, 255);
			clampedColor << " }";
			colorString = clampedColor.str();
		}
	}

	std::stringstream colorStream(colorString);
	return colorFactory.getColor(colorStream);
}
