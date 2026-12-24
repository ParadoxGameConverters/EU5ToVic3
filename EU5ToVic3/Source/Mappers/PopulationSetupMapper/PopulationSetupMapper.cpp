#include "PopulationSetupMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "PopulationSetupMapping.h"
#include <iterator>

void mappers::PopulationSetupMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing population setup rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Parsed " << literacySteps.size() << " literacy rules and " << wealthSteps.size() << " wealth rules.";
}

void mappers::PopulationSetupMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::PopulationSetupMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const PopulationSetupMapping mapping(theStream);
		if (mapping.getLiteracy())
			literacySteps.emplace(*mapping.getLiteracy(), mapping.getEffect());
		if (mapping.getRelativeDevelopment())
			wealthSteps.emplace(*mapping.getRelativeDevelopment(), mapping.getEffect());
	});
	registerRegex(commonItems::catchallRegex, [](const std::string& key, std::istream& theStream) {
		Log(LogLevel::Warning) << "Population setup: " << key << " is not something we know. Skipping.";
		commonItems::ignoreItem(key, theStream);
	});
}

std::string mappers::PopulationSetupMapper::getLiteracyEffectForLiteracy(const double literacy) const
{
	return pickEffect(literacySteps, literacy);
}

std::string mappers::PopulationSetupMapper::getWealthEffectForDevelopment(const double relativeDevelopment) const
{
	return pickEffect(wealthSteps, relativeDevelopment);
}

std::string mappers::PopulationSetupMapper::pickEffect(const std::map<double, std::string>& steps, const double value)
{
	// The highest step we reach.
	const auto nextStep = steps.upper_bound(value);
	if (nextStep == steps.begin())
		return {};
	return std::prev(nextStep)->second;
}
