#include "IdeaEffectsMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include <optional>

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

	// EU4ToVic3 had bolstering and suppression switched off, as Vic3 1.8 dropped them. 1.15 has them back as set_bolstering and
	// set_suppression, and they cost authority every week. So we bolster only the IG our government favors most, and suppress only the
	// one it dislikes most. Ties go to whoever comes first alphabetically, so the result doesn't depend on the order of the ideas.
	std::optional<std::pair<std::string, int>> favorite;
	std::optional<std::pair<std::string, int>> nemesis;
	for (const auto& [ig, count]: interestGroupCounter)
	{
		if (count >= 2)
			effect.rulingInterestGroups.emplace(ig);
		if (count > 0 && (!favorite || count > favorite->second))
			favorite = std::pair(ig, count);
		if (count < 0 && (!nemesis || count < nemesis->second))
			nemesis = std::pair(ig, count);
	}
	if (favorite)
		effect.boostedInterestGroups.emplace(favorite->first);
	if (nemesis)
		effect.suppressedInterestGroups.emplace(nemesis->first);

	return effect;
}
