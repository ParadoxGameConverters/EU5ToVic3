#include "Character.h"
#include "CharacterManager/EU5Character.h"
#include "CharacterTraitMapper/CharacterTraitMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include <algorithm>
#include <cctype>
#include <cmath>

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
	 const date& conversionDate)
{
	female = character.isFemale();

	// name!
	convertName(character, eu5LocLoader);

	// dates
	convertAge(character, ageShift, conversionDate);

	// traits
	convertTraits(character, characterTraitMapper);

	// are we dry and incompetent?
	if (isCharacterDryAndIncompetent(character))
	{
		const int seed = static_cast<unsigned char>(firstName[0]) * 17 + 11;
		if (const auto& trait = characterTraitMapper.getGratisIncompetency(seed); !trait.empty())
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
	else
		localizations[key]["english"] = prettifyKey(key);
}

void V3::Character::convertAge(const EU5::Character& character, const float ageShift, const date& conversionDate)
{
	birthDate = character.getBirthDate();
	age = static_cast<int>(std::round(conversionDate.diffInYears(birthDate)));

	// If Vic3 starts in 1836 instead of the day EU5 ended, our people are born as much later, so they're as old as they were.
	birthDate.ChangeByYears(static_cast<int>(std::round(ageShift)));
}

void V3::Character::convertTraits(const EU5::Character& character, const mappers::CharacterTraitMapper& characterTraitMapper)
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

	// get some skilltrait.
	if (const auto& skillTraits = characterTraitMapper.getSkillTraits(character); !skillTraits.empty())
		traits.insert(skillTraits.begin(), skillTraits.end());
}

bool V3::Character::isCharacterDryAndIncompetent(const EU5::Character& character) const
{
	if (!traits.empty())
		return false;

	// EU4ToVic3 drew the line at 4 of 18 skill pips. EU5 skills run 0-100, so that's about 70 of 300.
	const auto sum = character.getADM() + character.getDIP() + character.getMIL();
	return sum <= 70;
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
