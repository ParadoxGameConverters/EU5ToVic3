#include "NamedColorLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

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
			colorFactory.addNamedColor(colorName, theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Named color " << colorName << " is broken (" << e.what() << "). Skipping.";
		}
	});
}
