#include "CoASubstitutionMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>
#include <sstream>

void mappers::CoASubstitutionMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing coat of arms texture substitutions.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	sectionParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << getSubstitutionCount() << " substitutions loaded.";
}

void mappers::CoASubstitutionMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	sectionParser.clearRegisteredKeywords();
}

void mappers::CoASubstitutionMapper::registerKeys()
{
	for (const auto& folder: {"colored_emblems", "textured_emblems", "patterns"})
		registerKeyword(folder, [this, folder](std::istream& theStream) {
			const auto sectionBlob = commonItems::stringOfItem(theStream).getString();
			if (sectionBlob.find('{') == std::string::npos)
				return; // patterns = 7, someone's been editing.
			std::stringstream sectionStream(sectionBlob);
			currentFolder = folder;
			sectionParser.parseStream(sectionStream);
		});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	sectionParser.registerKeyword("link", [this](std::istream& theStream) {
		const auto linkBlob = commonItems::stringOfItem(theStream).getString();
		if (linkBlob.find('{') == std::string::npos)
			return;
		std::stringstream linkStream(linkBlob);
		const CoASubstitutionMapping mapping(linkStream);
		if (mapping.getVic3Texture().empty())
			return; // Nothing to stand in. Intentional or not, we can't use it.
		for (const auto& eu5Texture: mapping.getEU5Textures())
			substitutions[currentFolder].emplace(eu5Texture, mapping.getVic3Texture()); // First one wins.
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CoASubstitutionMapper::getVic3Texture(const std::string& folder, const std::string& eu5Texture) const
{
	if (const auto& folderItr = substitutions.find(folder); folderItr != substitutions.end())
		if (const auto& textureItr = folderItr->second.find(eu5Texture); textureItr != folderItr->second.end())
			return textureItr->second;
	return std::nullopt;
}

size_t mappers::CoASubstitutionMapper::getSubstitutionCount() const
{
	size_t count = 0;
	for (const auto& folderSubstitutions: substitutions | std::views::values)
		count += folderSubstitutions.size();
	return count;
}
