#include "MajorFormablesLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "MajorFormablesEntry.h"

void V3::MajorFormablesLoader::loadMajorFormables(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading Major formables.";
	registerKeys();
	if (const auto& file = modFS.GetActualFileLocation("common/country_formation/00_major_formables.txt"); file)
		parseFile(*file);
	else
		Log(LogLevel::Warning) << "No common/country_formation/00_major_formables.txt in the game. Major formables stay as they are.";
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << majorFormables.size() << " major formables.";
}

void V3::MajorFormablesLoader::loadMajorFormables(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::MajorFormablesLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& tag, std::istream& theStream) {
		majorFormables[tag] = MajorFormablesEntry(theStream);
	});
}
