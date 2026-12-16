#include "FlagNameLoader.h"
#include "CoatOfArmsLoader/ScriptedVariables.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <fstream>
#include <sstream>

void V3::FlagNameLoader::loadKnownFlags(const commonItems::ModFilesystem& modFS, const std::string& folder)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder(folder))
	{
		if (file.extension() != ".txt")
			continue;
		std::ifstream fileStream(file);
		std::stringstream script;
		script << fileStream.rdbuf();
		std::stringstream resolvedStream(EU5::resolveScriptedVariables(script.str(), file.string()));
		commonItems::absorbBOM(resolvedStream);
		parseStream(resolvedStream);
	}
	clearRegisteredKeywords();
}

void V3::FlagNameLoader::loadKnownFlags(std::istream& theStream)
{
	std::stringstream script;
	script << theStream.rdbuf();
	std::stringstream resolvedStream(EU5::resolveScriptedVariables(script.str(), "flag name stream"));
	registerKeys();
	parseStream(resolvedStream);
	clearRegisteredKeywords();
}

void V3::FlagNameLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& flagName, std::istream& theStream) {
		// REPLACE_OR_CREATE:SWE and friends define SWE all the same.
		auto name = flagName;
		if (const auto colon = name.find(':'); colon != std::string::npos)
			name = name.substr(colon + 1);
		knownFlags.emplace(name);
		commonItems::ignoreItem(flagName, theStream);
	});
}
