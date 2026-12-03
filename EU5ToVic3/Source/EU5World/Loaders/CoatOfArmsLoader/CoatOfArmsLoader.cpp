#include "CoatOfArmsLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ScriptedVariables.h"
#include <fstream>
#include <ranges>
#include <sstream>

void EU5::CoatOfArmsLoader::loadCoatsOfArms(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& root: {"main_menu", "in_game"})
		for (const auto& file: modFS.GetAllFilesInFolder(std::string(root) + "/common/coat_of_arms/coat_of_arms"))
		{
			if (file.extension() != ".txt")
				continue;
			std::ifstream fileStream(file);
			std::stringstream script;
			script << fileStream.rdbuf();
			std::stringstream resolvedStream(resolveScriptedVariables(script.str()));
			commonItems::absorbBOM(resolvedStream);
			parseStream(resolvedStream);
		}
	clearRegisteredKeywords();

	for (const auto& root: {"main_menu", "in_game"})
		for (const auto& folder: {"patterns", "colored_emblems", "textured_emblems"})
			for (const auto& file: modFS.GetAllFilesInFolder(std::string(root) + "/gfx/coat_of_arms/" + folder))
				textures[folder][file.filename().string()] = file;

	auto textureCount = 0;
	for (const auto& folderTextures: textures | std::views::values)
		textureCount += static_cast<int>(folderTextures.size());
	Log(LogLevel::Info) << "<> " << coatsOfArms.size() << " coats of arms and " << textureCount << " textures for them loaded.";
}

void EU5::CoatOfArmsLoader::loadCoatsOfArms(std::istream& theStream)
{
	std::stringstream script;
	script << theStream.rdbuf();
	std::stringstream resolvedStream(resolveScriptedVariables(script.str()));
	registerKeys();
	parseStream(resolvedStream);
	clearRegisteredKeywords();
}

void EU5::CoatOfArmsLoader::loadDynamicCoatsOfArms(std::istream& theStream)
{
	registerDynamicKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
	nameMapParser.clearRegisteredKeywords();

	auto counter = 0;
	for (const auto& [name, ID]: dynamicNames)
	{
		if (const auto& coaItr = dynamicCoatsOfArms.find(ID); coaItr != dynamicCoatsOfArms.end())
		{
			coatsOfArms[name] = coaItr->second;
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "Save's coat of arms " << name << " points to " << ID << ", which isn't there. Ignoring.";
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " coats of arms made up during play.";
}

std::shared_ptr<EU5::CoatOfArms> EU5::CoatOfArmsLoader::getCoatOfArms(const std::string& key) const
{
	if (const auto& coaItr = coatsOfArms.find(key); coaItr != coatsOfArms.end())
		return coaItr->second;
	return nullptr;
}

std::optional<std::filesystem::path> EU5::CoatOfArmsLoader::getTexturePath(const std::string& folder, const std::string& texture) const
{
	if (const auto& folderItr = textures.find(folder); folderItr != textures.end())
		if (const auto& textureItr = folderItr->second.find(texture); textureItr != folderItr->second.end())
			return textureItr->second;
	return std::nullopt;
}

void EU5::CoatOfArmsLoader::registerKeys()
{
	registerKeyword("template", commonItems::ignoreItem); // Random generation templates. Not coats, and no country flies them.
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		const auto coaBlob = commonItems::stringOfItem(theStream).getString();
		if (coaBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Coat of arms " << key << " is not a block (" << coaBlob << "). Ignoring.";
			return;
		}
		std::stringstream coaStream(coaBlob);
		coatsOfArms[key] = std::make_shared<CoatOfArms>(coaStream); // Mods override.
	});
}

void EU5::CoatOfArmsLoader::registerDynamicKeys()
{
	registerKeyword("coat_of_arms_manager_database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerKeyword("coat_of_arms_manager_name_map", [this](std::istream& theStream) {
		nameMapParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& ID, std::istream& theStream) {
		const auto coaBlob = commonItems::stringOfItem(theStream).getString();
		if (coaBlob.find('{') == std::string::npos)
			return; // 123=none, the usual junk.
		std::stringstream coaStream(coaBlob);
		dynamicCoatsOfArms[std::stoll(ID)] = std::make_shared<CoatOfArms>(coaStream);
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	nameMapParser.registerRegex(commonItems::catchallRegex, [this](const std::string& name, std::istream& theStream) {
		const auto ID = commonItems::getString(theStream);
		try
		{
			dynamicNames[name] = std::stoll(ID);
		}
		catch (const std::exception&)
		{
			Log(LogLevel::Warning) << "Save's coat of arms " << name << " has a nonsensical ID " << ID << ". Ignoring.";
		}
	});
}
