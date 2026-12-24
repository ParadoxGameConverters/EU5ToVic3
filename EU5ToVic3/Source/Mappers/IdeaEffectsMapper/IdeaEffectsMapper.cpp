#include "IdeaEffectsMapper.h"
#include "CommonRegexes.h"
#include "Log.h"

void mappers::IdeaEffectsMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading Idea Effects.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ideaEffects.size() << " effects loaded.";
}

void mappers::IdeaEffectsMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::IdeaEffectsMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& ideaName, std::istream& theStream) {
		ideaEffects.emplace(ideaName, IdeaEffectsMapping(theStream));
	});
}

mappers::IdeaEffect mappers::IdeaEffectsMapper::getEffectForIdeas(const std::set<std::string>& ideas) const
{
	// EU5 has no idea groups. What it has is a government type, laws and policies, reforms, estate privileges and societal values,
	// and those say just as much about a country. Whatever of them we have an effect for, counts.
	IdeaEffect effect;
	std::map<std::string, int> interestGroupCounter;
	for (const auto& idea: ideas)
	{
		if (!ideaEffects.contains(idea))
			continue; // No need to scream for unmapped mod ideas
		const auto& ideaEffect = ideaEffects.at(idea);
		effect.literacy += ideaEffect.getLiteracy();
		effect.adm += ideaEffect.getAdm();
		effect.dip += ideaEffect.getDip();
		effect.mil += ideaEffect.getMil();
		for (const auto& ig: ideaEffect.getBoostedInterestGroups())
			++interestGroupCounter[ig];
		for (const auto& noIg: ideaEffect.getSuppressedInterestGroups())
			--interestGroupCounter[noIg];
	}

	// No bolstering or suppression: Vic3 1.15 only bolsters and suppresses political movements, and there are none in history files.
	auto mostPoints = 0;
	for (const auto& [ig, count]: interestGroupCounter)
	{
		if (count < 2)
			continue;
		effect.rulingInterestGroups.emplace(ig);
		if (count > mostPoints)
		{
			mostPoints = count;
			effect.strongestInterestGroup = ig;
		}
	}

	return effect;
}
