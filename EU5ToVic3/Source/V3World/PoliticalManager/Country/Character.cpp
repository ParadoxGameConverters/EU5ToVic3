#include "Character.h"
#include "CharacterManager/EU5Character.h"
#include "CharacterTraitMapper/CharacterTraitMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <ranges>
#include <set>
#include <sstream>
#include <vector>

namespace
{
std::string prettifyKey(const std::string& key)
{
	// name_magnus -> Magnus, bjalbo_atten_dynasty -> Bjalbo Atten. For keys EU5 has no text for in any language.
	auto text = key;
	if (text.starts_with("name_"))
		text = text.substr(5);
	if (text.ends_with("_dynasty"))
		text = text.substr(0, text.size() - 8);
	std::ranges::replace(text, '_', ' ');
	auto capitalize = true;
	for (auto& letter: text)
	{
		if (capitalize)
			letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
		capitalize = letter == ' ';
	}
	return text;
}

std::string sanitizeKey(std::string key)
{
	// Loc keys go unquoted into history. Anything that isn't a plain word would break the file.
	std::ranges::replace_if(
		 key,
		 [](const char letter) {
			 return !std::isalnum(static_cast<unsigned char>(letter)) && letter != '_' && letter != '.' && letter != '-';
		 },
		 '_');
	return key;
}

std::vector<std::map<std::string, std::string>> collectNameParts(const std::string& key, const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	// Each part of a double name, language -> text, with an english one made up from the key where EU5 has none.
	std::vector<std::map<std::string, std::string>> parts;
	std::stringstream keyStream(key);
	std::string part;
	while (std::getline(keyStream, part, '.'))
	{
		if (part.empty() || part.ends_with("_language") || part.ends_with("_dialect"))
			continue;
		auto texts = eu5LocLoader.getTextInEachLanguage(part).value_or(std::map<std::string, std::string>{});
		if (!texts.contains("english"))
			texts["english"] = prettifyKey(part);
		parts.emplace_back(texts);
	}
	return parts;
}

std::map<std::string, std::string> joinNameParts(const std::vector<std::map<std::string, std::string>>& parts)
{
	// language -> the parts in that language, or in english where a part has no text in it.
	std::set<std::string> languages = {"english"};
	for (const auto& texts: parts)
		for (const auto& language: texts | std::views::keys)
			languages.emplace(language);

	std::map<std::string, std::string> joined;
	for (const auto& language: languages)
	{
		std::string text;
		for (const auto& texts: parts)
		{
			if (!text.empty())
				text += " ";
			text += texts.contains(language) ? texts.at(language) : texts.at("english");
		}
		std::ranges::replace(text, '"', '\'');
		joined[language] = text;
	}
	return joined;
}
} // namespace

V3::Character::Character(const EU5::Character& character,
	 const mappers::CharacterTraitMapper& characterTraitMapper,
	 const float ageShift,
	 const ClayManager& clayManager,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const EU5::EU5LocalizationLoader& eu5LocLoader,
	 const std::string& capitalStateName,
	 const std::string& tag,
	 const date& conversionDate,
	 const bool asCommander)
{
	female = character.isFemale();

	// name!
	convertName(character, eu5LocLoader);

	// leadership
	if (asCommander)
		convertLeadership(character);

	// dates
	convertAge(character, ageShift, conversionDate);

	// traits
	convertTraits(character, characterTraitMapper, asCommander);
	addGratisTraits(character, characterTraitMapper);

	// culture & religion
	if (!character.getCulture().empty())
	{
		if (const auto& cultureMatch = cultureMapper
				  .suspiciousCultureMatch(clayManager, cultureLoader, religionLoader, character.getCulture(), character.getReligion(), capitalStateName, tag);
			 cultureMatch)
			culture = *cultureMatch;
	}
	if (!character.getReligion().empty())
	{
		if (const auto& religionMatch = religionMapper.getV3Religion(character.getReligion()); religionMatch)
			religion = *religionMatch;
	}

	// rest is up to country.
}

void V3::Character::addGratisTraits(const EU5::Character& character, const mappers::CharacterTraitMapper& characterTraitMapper)
{
	// are we dry and incompetent?
	if (isCharacterDryAndIncompetent(character))
	{
		const int seed = static_cast<unsigned char>(firstName[0]) * 17 + 11;
		if (const auto& trait = characterTraitMapper.getGratisIncompetency(seed); !trait.empty())
			traits.emplace(trait);
	}

	// are we a commander that's semi-dry and hypercompetent?
	if (isCommanderSemiDryAndHyperCompetent(character))
	{
		const int seed = static_cast<unsigned char>(firstName[0]) * 14 + 82;
		if (const auto& trait = characterTraitMapper.getGratisVeterancy(seed); !trait.empty())
			traits.emplace(trait);
	}

	// are we semi-dry and OLD?
	if (isCharacterSemiDryAndOld())
	{
		const int seed = static_cast<unsigned char>(firstName[0]) * 11 + 51;
		if (const auto& trait = characterTraitMapper.getGratisAgeism(seed); !trait.empty())
			traits.emplace(trait);
	}

	// Are we young?
	if (age < 15)
		traits.emplace("trait_child");

	// are we *still* dry?
	if (traits.empty())
	{
		const int seed = static_cast<unsigned char>(firstName[0]) * 19 + 31;
		if (seed % 3 == 0)
			if (const auto& trait = characterTraitMapper.getGratisDisorder(seed); !trait.empty())
				traits.emplace(trait);
	}
}

void V3::Character::convertName(const EU5::Character& character, const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	firstName = sanitizeKey(character.getFirstName());
	if (firstName.empty())
	{
		// We CAN get people without a name. Mods and whatnot. Not my problem.
		firstName = female ? "Bobbina" : "Bob";
		localizations[firstName]["english"] = firstName;
	}
	else
		addLocalization(firstName, eu5LocLoader);

	if (!character.getDynastyName().empty())
	{
		lastName = sanitizeKey(character.getDynastyName());
		addLocalization(lastName, eu5LocLoader);
	}
}

void V3::Character::addLocalization(const std::string& key, const EU5::EU5LocalizationLoader& eu5LocLoader)
{
	if (const auto& texts = eu5LocLoader.getTextInEachLanguage(key); texts && !texts->empty())
	{
		for (const auto& [language, text]: *texts)
		{
			auto cleanText = text;
			std::ranges::replace(cleanText, '"', '\'');
			localizations[key][language] = cleanText;
		}
		if (!localizations.at(key).contains("english"))
			localizations.at(key)["english"] = prettifyKey(key);
	}
	else if (key.contains('.'))
	{
		// Double names (name_paul.name_alvin) have no key of their own. We put them together from their parts, in each language.
		for (const auto& [language, text]: joinNameParts(collectNameParts(key, eu5LocLoader)))
			localizations[key][language] = text;
	}
	else
		localizations[key]["english"] = prettifyKey(key);
}

void V3::Character::convertAge(const EU5::Character& character, const float ageShift, const date& conversionDate)
{
	birthDate = character.getBirthDate();
	age = static_cast<int>(std::round(conversionDate.diffInYears(birthDate)));

	// If Vic3 starts in 1836 instead of the day EU5 ended, our people are born as much later, so they're as old as they were.
	birthDate.ChangeByYears(static_cast<int>(std::round(ageShift)));
	// Rounding to whole years moves babies born between New Year and the save's date into 1836, after the game starts. They're
	// born on the last day of 1835 instead.
	if (ageShift != 0 && birthDate > date("1835.12.31"))
		birthDate = date("1835.12.31");
}

void V3::Character::convertTraits(const EU5::Character& character, const mappers::CharacterTraitMapper& characterTraitMapper, const bool asCommander)
{
	// usually rulers have up to three personality traits. We can't map all of them, so pick just the first that maps.
	for (const auto& eu5Trait: character.getTraits())
		if (const auto& personalityMatch = characterTraitMapper.getPersonality(eu5Trait); personalityMatch)
		{
			traits.emplace(*personalityMatch);
			break;
		}

	// Conditions are another matter. A sickly ruler is sickly.
	for (const auto& eu5Trait: character.getTraits())
		if (const auto& conditionMatch = characterTraitMapper.getCondition(eu5Trait); conditionMatch)
			traits.emplace(*conditionMatch);

	// So is a cannoneer: an EU5 trait for a craft Vic3 has a skill for brings it along.
	for (const auto& eu5Trait: character.getTraits())
		if (const auto& skillMatch = characterTraitMapper.getSkill(eu5Trait); skillMatch)
			traits.emplace(*skillMatch);

	// get some skilltrait.
	if (const auto& skillTraits = characterTraitMapper.getSkillTraits(character, asCommander); !skillTraits.empty())
		traits.insert(skillTraits.begin(), skillTraits.end());
}

bool V3::Character::isCharacterDryAndIncompetent(const EU5::Character& character) const
{
	if (!traits.empty())
		return false;

	// EU5 skills run 0-100 each. Three of them adding up to 70 or less make a poor ruler.
	const auto sum = character.getADM() + character.getDIP() + character.getMIL();
	return sum <= 70;
}

void V3::Character::convertLeadership(const EU5::Character& character)
{
	const auto& role = character.getCommanderRole();
	if (role == "general")
		general = true;
	else if (role == "admiral" || role == "explorer")
		admiral = true;
	else
		return;

	// EU5 commanders lead with their mil, 0-100. Mil 30 makes rank 2, 50 rank 3, 70 rank 4, and only 90+ makes a rank 5 marshal. An 1828 save
	// had about 380 commanders, 13 of them at 90+.
	commanderRank = makeCommanderRank(static_cast<int>(std::round(character.getMIL() / 20)));
}

bool V3::Character::isCommanderSemiDryAndHyperCompetent(const EU5::Character& character) const
{
	// Mil 80 and up, of 100, is hypercompetent.
	if (traits.size() > 1)
		return false;
	if (!general && !admiral)
		return false;
	return character.getMIL() >= 80;
}

bool V3::Character::isCharacterSemiDryAndOld() const
{
	if (traits.size() > 1)
		return false;
	return age > 70;
}

std::string V3::Character::makeCommanderRank(const int rank)
{
	return "commander_rank_" + std::to_string(std::clamp(rank, 1, 5));
}
