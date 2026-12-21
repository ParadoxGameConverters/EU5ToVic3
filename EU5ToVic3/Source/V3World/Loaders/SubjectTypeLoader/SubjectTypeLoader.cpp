#include "SubjectTypeLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
const std::string subjectTypePrefix = "subject_type_";
}

void V3::SubjectTypeLoader::loadSubjectTypes(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading subject types.";
	registerKeys();
	for (const auto& fileName: modFS.GetAllFilesInFolder("common/subject_types"))
		if (fileName.extension() == ".txt")
			parseFile(fileName);
	clearRegisteredKeywords();
	subjectTypeParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << subjectTypes.size() << " subject types.";
}

void V3::SubjectTypeLoader::loadSubjectTypes(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	subjectTypeParser.clearRegisteredKeywords();
}

void V3::SubjectTypeLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& name, std::istream& theStream) {
		if (!name.starts_with(subjectTypePrefix))
		{
			commonItems::ignoreItem(name, theStream);
			return;
		}
		startsPlays = false;
		subjectTypeParser.parseStream(theStream);
		const auto& type = name.substr(subjectTypePrefix.size());
		subjectTypes.emplace(type);
		if (startsPlays)
			typesStartingPlays.emplace(type);
		else
			typesStartingPlays.erase(type); // Mods override.
	});

	subjectTypeParser.registerKeyword("can_start_own_diplomatic_plays", [this](std::istream& theStream) {
		startsPlays = commonItems::getString(theStream) == "yes";
	});
	subjectTypeParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
