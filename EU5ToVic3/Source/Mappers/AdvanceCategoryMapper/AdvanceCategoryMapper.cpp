#include "AdvanceCategoryMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::AdvanceCategoryMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << categories.size() << " advance keys sorted into categories, " << ignoredKeys.size() << " ignored.";
}

void mappers::AdvanceCategoryMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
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
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::AdvanceCategoryMapper::loadCategory(std::istream& theStream, const std::string& category)
{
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
