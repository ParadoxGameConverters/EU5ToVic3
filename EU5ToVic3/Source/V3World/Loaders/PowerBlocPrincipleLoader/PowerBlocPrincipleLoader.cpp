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
	Log(LogLevel::Info) << "<> Loaded primary principles of " << primaryPrinciples.size() << " power bloc identities.";
}

void V3::PowerBlocPrincipleLoader::loadPrincipleGroups(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::PowerBlocPrincipleLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		const auto group = PowerBlocPrincipleGroup(theStream);
		if (!group.getPrimaryIdentity().empty() && !group.getLevels().empty())
			primaryPrinciples.emplace(group.getPrimaryIdentity(), group.getLevels().front()); // The first group that's primary for it.
	});
}

std::optional<std::string> V3::PowerBlocPrincipleLoader::getPrimaryPrinciple(const std::string& identity) const
{
	if (const auto& principleItr = primaryPrinciples.find(identity); principleItr != primaryPrinciples.end())
		return principleItr->second;
	return std::nullopt;
}
