#include "LawMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::LawMapping::LawMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LawMapping::registerKeys()
{
	registerKeyword("gov", [this](std::istream& theStream) {
		for (const auto& entry: commonItems::getStrings(theStream))
			governments.emplace(entry);
	});
	registerKeyword("policies", [this](std::istream& theStream) {
		for (const auto& entry: commonItems::getStrings(theStream))
			policies.emplace(entry);
	});
	registerKeyword("reforms", [this](std::istream& theStream) {
		for (const auto& entry: commonItems::getStrings(theStream))
			reforms.emplace(entry);
	});
	registerKeyword("privileges", [this](std::istream& theStream) {
		for (const auto& entry: commonItems::getStrings(theStream))
			privileges.emplace(entry);
	});
	registerKeyword("values", [this](std::istream& theStream) {
		for (const auto& entry: commonItems::getStrings(theStream))
			values.emplace(entry);
	});
	registerKeyword("old_world_only", [this](std::istream& theStream) {
		oldWorldOnly = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double mappers::LawMapping::getScore(const std::string& government, const std::set<std::string>& elements) const
{
	double score = 0;
	if (governments.contains(government))
		score += 0.01; // we're just tagging this choice as fallback.
	for (const auto& element: elements)
	{
		if (policies.contains(element))
			++score;
		if (reforms.contains(element))
			++score;
		if (privileges.contains(element))
			++score;
		if (values.contains(element))
			++score;
	}
	return score;
}
