#include "AdvanceLoader.h"
#include "AdvanceEntry.h"
#include "CommonRegexes.h"
#include "Log.h"

void EU5::AdvanceLoader::loadAdvances(const commonItems::ModFilesystem& modFS, const mappers::AdvanceCategoryMapper& categoryMapper)
{
	registerKeys(categoryMapper);
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/advances"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << advances.size() << " advances loaded.";
	reportUnknownKeys();
}

void EU5::AdvanceLoader::loadAdvances(std::istream& theStream, const mappers::AdvanceCategoryMapper& categoryMapper)
{
	registerKeys(categoryMapper);
	parseStream(theStream);
	clearRegisteredKeywords();
	reportUnknownKeys();
}

void EU5::AdvanceLoader::registerKeys(const mappers::AdvanceCategoryMapper& categoryMapper)
{
	registerRegex(commonItems::catchallRegex, [this, &categoryMapper](const std::string& advanceName, std::istream& theStream) {
		const AdvanceEntry advanceEntry(theStream, categoryMapper);
		if (advanceEntry.foundScalar())
			return;																													 // Not an advance. Variables (@x = 5) and junk.
		advances[advanceName] = Advance{advanceName, advanceEntry.getAge(), advanceEntry.getCategory()}; // Mods override.
		unknownKeys.insert(advanceEntry.getUnknownKeys().begin(), advanceEntry.getUnknownKeys().end());
	});
}

void EU5::AdvanceLoader::reportUnknownKeys() const
{
	// New keys come with patches and mods. Either the converter is behind the game, or the mods' keys were never added to
	// advance_categories.txt. Until they are, they don't vote.
	if (unknownKeys.empty())
		return;
	for (const auto& key: unknownKeys)
		Log(LogLevel::Debug) << "Advance key " << key << " is not in advance_categories.txt.";
	Log(LogLevel::Warning) << unknownKeys.size() << " advance keys are not in advance_categories.txt (" << *unknownKeys.begin()
								  << " and others). They don't count towards any technology.";
}

std::optional<EU5::Advance> EU5::AdvanceLoader::getAdvance(const std::string& name) const
{
	if (const auto& advance = advances.find(name); advance != advances.end())
		return advance->second;
	return std::nullopt;
}
