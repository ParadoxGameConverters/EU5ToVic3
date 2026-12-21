#include "PowerBlocPrincipleLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void V3::PowerBlocPrincipleLoader::loadPrincipleGroups(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading power bloc principle groups.";
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/power_bloc_principle_groups"))
		if (fileName.extension() == ".txt")
			parseFile(fileName);
	clearRegisteredKeywords();
	groupParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded primary principles of " << primaryPrinciples.size() << " power bloc identities.";
}

void V3::PowerBlocPrincipleLoader::loadPrincipleGroups(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	groupParser.clearRegisteredKeywords();
}

void V3::PowerBlocPrincipleLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		groupIdentity.clear();
		groupLevels.clear();
		groupParser.parseStream(theStream);
		if (!groupIdentity.empty() && !groupLevels.empty())
			primaryPrinciples.emplace(groupIdentity, groupLevels.front()); // The first group that's primary for it.
	});

	groupParser.registerKeyword("primary_for_identity", [this](std::istream& theStream) {
		groupIdentity = commonItems::getString(theStream);
	});
	groupParser.registerKeyword("levels", [this](std::istream& theStream) {
		groupLevels = commonItems::getStrings(theStream);
	});
	groupParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> V3::PowerBlocPrincipleLoader::getPrimaryPrinciple(const std::string& identity) const
{
	if (const auto& principleItr = primaryPrinciples.find(identity); principleItr != primaryPrinciples.end())
		return principleItr->second;
	return std::nullopt;
}
