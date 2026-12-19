#include "AdvanceCategoryMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void mappers::AdvanceCategoryMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	verifyAlternatives();
	Log(LogLevel::Info) << "<> " << categories.size() << " advance keys sorted into categories, " << ignoredKeys.size() << " ignored.";
}

void mappers::AdvanceCategoryMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	verifyAlternatives();
}

void mappers::AdvanceCategoryMapper::registerKeys()
{
	registerKeyword("military", [this](std::istream& theStream) {
		loadCategory(theStream, "mil");
	});
	registerKeyword("production", [this](std::istream& theStream) {
		loadCategory(theStream, "dip");
	});
	registerKeyword("society", [this](std::istream& theStream) {
		loadCategory(theStream, "adm");
	});
	registerKeyword("ignore", [this](std::istream& theStream) {
		for (const auto& key: commonItems::getStrings(theStream))
			ignoredKeys.emplace(key);
	});
	registerKeyword("alternatives", [this](std::istream& theStream) {
		loadAlternatives(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::AdvanceCategoryMapper::loadAlternatives(std::istream& theStream)
{
	const auto& keys = commonItems::getStrings(theStream);
	if (keys.empty())
		return;
	for (const auto& key: keys)
		if (const auto& [keyItr, inserted] = alternatives.emplace(key, keys.front()); !inserted)
			Log(LogLevel::Warning) << "Advance key " << key << " is in two alternatives blocks. Keeping it with " << keyItr->second << ".";
}

void mappers::AdvanceCategoryMapper::verifyAlternatives() const
{
	// Alternatives only say how many votes a bonus gets. What it votes for is still up to its category.
	for (const auto& key: alternatives | std::views::keys)
		if (!categories.contains(key))
			Log(LogLevel::Warning) << "Advance key " << key << " is among alternatives but in no category. It won't vote.";
}

void mappers::AdvanceCategoryMapper::loadCategory(std::istream& theStream, const std::string& category)
{
	// The first listing of a key wins. Listing it again under another category warns; a repeat in the same one is harmless.
	for (const auto& key: commonItems::getStrings(theStream))
		if (const auto& [keyItr, inserted] = categories.emplace(key, category); !inserted && keyItr->second != category)
			Log(LogLevel::Warning) << "Advance key " << key << " is listed as both " << keyItr->second << " and " << category << ". Keeping " << keyItr->second
										  << ".";
}

std::optional<std::string> mappers::AdvanceCategoryMapper::getCategory(const std::string& key) const
{
	if (const auto& categoryItr = categories.find(key); categoryItr != categories.end())
		return categoryItr->second;
	return std::nullopt;
}

std::optional<std::string> mappers::AdvanceCategoryMapper::getAlternatives(const std::string& key) const
{
	if (const auto& alternativesItr = alternatives.find(key); alternativesItr != alternatives.end())
		return alternativesItr->second;
	return std::nullopt;
}
