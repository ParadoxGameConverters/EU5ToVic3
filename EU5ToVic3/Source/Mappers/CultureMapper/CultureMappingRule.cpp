#include "CultureMappingRule.h"
#include "ClayManager/ClayManager.h"
#include "CommonRegexes.h"
#include "CultureLoader/CultureLoader.h"
#include "ParserHelpers.h"
#include "ReligionLoader/ReligionLoader.h"
#include <algorithm>
#include <sstream>

void mappers::CultureMappingRule::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureMappingRule::loadMappingRules(const std::string& theString)
{
	registerKeys();
	auto theStream = std::stringstream(theString);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureMappingRule::registerKeys()
{
	registerRegex(R"(@\w+)", [this](const std::string& macro, std::istream& theStream) {
		requestedMacros.insert(macro);
	});
	registerKeyword("vic3", [this](std::istream& theStream) {
		v3culture = commonItems::getString(theStream);
	});
	registerKeyword("eu5", [this](std::istream& theStream) {
		cultures.insert(commonItems::getString(theStream));
	});
	registerKeyword("eu5group", [this](std::istream& theStream) {
		cultureGroups.insert(commonItems::getString(theStream));
	});
	registerKeyword("eu5language", [this](std::istream& theStream) {
		languages.insert(commonItems::getString(theStream));
	});
	registerKeyword("eu5dialect", [this](std::istream& theStream) {
		dialects.insert(commonItems::getString(theStream));
	});
	registerKeyword("eu5religion", [this](std::istream& theStream) {
		religions.insert(commonItems::getString(theStream));
	});
	registerKeyword("eu5religiongroup", [this](std::istream& theStream) {
		religionGroups.insert(commonItems::getString(theStream));
	});
	registerKeyword("region", [this](std::istream& theStream) {
		regions.insert(commonItems::getString(theStream));
	});
	registerKeyword("owner", [this](std::istream& theStream) {
		owners.insert(commonItems::getString(theStream));
	});
	registerKeyword("neoculture_override", [this](std::istream& theStream) {
		neocultureOverride = (commonItems::getString(theStream) == "yes");
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::CultureMappingRule::cultureFits(const EU5::CultureLoader& cultureLoader, const std::string& eu5culture) const
{
	// Any of the cultural keys will do. A rule saying "eu5 = x eu5group = y" catches x and everyone in y.
	if (cultures.contains(eu5culture))
		return true;

	if (!cultureGroups.empty())
		if (const auto& incCultureGroups = cultureLoader.getCultureGroups(eu5culture); incCultureGroups)
			for (const auto& group: *incCultureGroups)
				if (cultureGroups.contains(group))
					return true;

	if (!languages.empty())
		if (const auto& incLanguage = cultureLoader.getLanguage(eu5culture); incLanguage && languages.contains(*incLanguage))
			return true;

	if (!dialects.empty())
		if (const auto& incDialect = cultureLoader.getDialect(eu5culture); incDialect && dialects.contains(*incDialect))
			return true;

	return false;
}

std::optional<std::string> mappers::CultureMappingRule::cultureMatch(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& eu5culture,
	 const std::string& eu5religion,
	 const std::string& v3state,
	 const std::string& v3ownerTag) const
{
	// We need at least a viable incoming EU5 culture, and then every condition the rule sets must hold.
	if (eu5culture.empty() || !cultureFits(cultureLoader, eu5culture))
		return std::nullopt;
	if (!ownerFits(v3ownerTag) || !religionFits(religionLoader, eu5religion) || !regionFits(clayManager, v3state))
		return std::nullopt;
	return v3culture;
}

bool mappers::CultureMappingRule::ownerFits(const std::string& v3ownerTag) const
{
	return owners.empty() || (!v3ownerTag.empty() && owners.contains(v3ownerTag));
}

bool mappers::CultureMappingRule::religionFits(const EU5::ReligionLoader& religionLoader, const std::string& eu5religion) const
{
	if (religions.empty() && religionGroups.empty())
		return true;
	if (eu5religion.empty())
		return false;
	// A religion without a group can still match by name.
	if (religions.contains(eu5religion))
		return true;

	const auto& religionGroup = religionLoader.getGroupForReligion(eu5religion);
	return religionGroup && religionGroups.contains(*religionGroup);
}

bool mappers::CultureMappingRule::regionFits(const V3::ClayManager& clayManager, const std::string& v3state) const
{
	if (regions.empty())
		return true;
	if (v3state.empty())
		return false;

	// Regions can change between versions, so an invalid region name is skipped, not reported.
	return std::ranges::any_of(regions, [&clayManager, &v3state](const auto& region) {
		return clayManager.regionIsValid(region) && clayManager.stateIsInRegion(v3state, region);
	});
}

std::optional<std::string> mappers::CultureMappingRule::cultureRegionalMatch(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& eu5culture,
	 const std::string& eu5religion,
	 const std::string& v3state,
	 const std::string& v3ownerTag) const
{
	// This is useful for generating neocultures in specific target regions like the new world without actually being there.

	// This is a regional match. We need a mapping within the given SPECIFIC region, so if the
	// mapping rule has no regional qualifiers it needs to fail.

	// If we have a Neoculture Override, cheat and try to match anyway. This way brazilians match brazilian directly although the link lacks region.
	if (regions.empty() && !neocultureOverride)
		return std::nullopt;

	// Otherwise, as usual.
	return cultureMatch(clayManager, cultureLoader, religionLoader, eu5culture, eu5religion, v3state, v3ownerTag);
}

std::optional<std::string> mappers::CultureMappingRule::cultureNonRegionalNonReligiousMatch(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& eu5culture,
	 const std::string& eu5religion,
	 const std::string& v3state,
	 const std::string& v3ownerTag) const
{
	// This is useful when generating neocultures by asking what a given original culture maps to absent any specific qualifiers.

	// This is a non regional non religious match. We need a mapping without any region/religion, so if the
	// mapping rule has any regional/religious qualifiers it needs to fail.
	if (!regions.empty())
		return std::nullopt;
	if (!religions.empty() || !religionGroups.empty())
		return std::nullopt;

	// Otherwise, as usual.
	return cultureMatch(clayManager, cultureLoader, religionLoader, eu5culture, eu5religion, v3state, v3ownerTag);
}
