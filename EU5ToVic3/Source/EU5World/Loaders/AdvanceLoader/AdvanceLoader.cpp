#include "AdvanceLoader.h"
#include "AdvanceEntry.h"
#include "CommonRegexes.h"
#include "Log.h"

void EU5::AdvanceLoader::loadAdvances(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/advances"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << advances.size() << " advances loaded.";
}

void EU5::AdvanceLoader::loadAdvances(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::AdvanceLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& advanceName, std::istream& theStream) {
		const AdvanceEntry advanceEntry(theStream);
		if (advanceEntry.foundScalar())
			return;																													 // Not an advance. Variables (@x = 5) and junk.
		advances[advanceName] = Advance{advanceName, advanceEntry.getAge(), advanceEntry.getCategory()}; // Mods override.
	});
}

std::optional<EU5::Advance> EU5::AdvanceLoader::getAdvance(const std::string& name) const
{
	if (const auto& advance = advances.find(name); advance != advances.end())
		return advance->second;
	return std::nullopt;
}
