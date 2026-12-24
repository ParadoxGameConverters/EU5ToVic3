#include "NamedColors.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::NamedColors::loadColors(const commonItems::ModFilesystem& modFS)
{
	for (const auto& file: modFS.GetAllFilesInFolder("common/named_colors"))
	{
		if (file.extension() != ".txt")
			continue;
		registerKeys(file.filename().string());
		parseFile(file);
		clearRegisteredKeywords();
	}
}

void mappers::NamedColors::loadColors(std::istream& theStream, const std::string& fileName)
{
	registerKeys(fileName);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NamedColors::registerKeys(const std::string& fileName)
{
	// Every file wraps its colors in a colors block.
	registerKeyword("colors", [fileName](std::istream& theStream) {
		NamedColors().loadColors(theStream, fileName);
	});
	registerRegex(commonItems::catchallRegex, [fileName](const std::string& colorName, std::istream& theStream) {
		try
		{
			laFabricaDeColor.addNamedColor(colorName, theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Vic3 named color " << colorName << " in " << fileName << " is broken (" << e.what() << "). Skipping.";
		}
	});
}
