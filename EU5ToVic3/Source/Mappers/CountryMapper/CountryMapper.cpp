#include "CountryMapper.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <iomanip>
#include <stdexcept>

void mappers::CountryMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing country mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << countryMappingRules.size() << " rules loaded.";
}

void mappers::CountryMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const CountryMapping newMapping(theStream);
		if (!newMapping.getEU5Tag() && !newMapping.getName())
		{
			Log(LogLevel::Warning) << "A link to " << newMapping.getV3Tag().value_or("nothing")
										  << " in country_mappings.txt has neither eu5 nor name, ignoring it.";
			return;
		}
		countryMappingRules.emplace_back(newMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::string mappers::CountryMapper::generateNewTag()
{
	// A 1337 observer save has 1693 living countries, and Decentralized World already holds some 570 of the A00..X99 tags.
	// Two digits alone won't stretch, so once they run out we go on with a digit and a letter (X0A, X0B...), still non-canon.
	while (generatedV3TagPrefix >= 'A')
	{
		std::ostringstream generatedV3TagStream;
		generatedV3TagStream << generatedV3TagPrefix;
		if (!generatingAlphaSuffixes)
			generatedV3TagStream << std::setfill('0') << std::setw(2) << generatedV3TagSuffix;
		else
			generatedV3TagStream << generatedV3TagSuffix / 26 << static_cast<char>('A' + generatedV3TagSuffix % 26);
		auto v3Tag = generatedV3TagStream.str();

		++generatedV3TagSuffix;
		if (generatedV3TagSuffix > (generatingAlphaSuffixes ? 259 : 99))
		{
			generatedV3TagSuffix = 0;
			--generatedV3TagPrefix;
			if (generatedV3TagPrefix < 'A' && !generatingAlphaSuffixes)
			{
				generatingAlphaSuffixes = true;
				generatedV3TagPrefix = 'X';
			}
		}

		if (!tagIsAlreadyAssigned(v3Tag) && !knownVanillaV3Tags.contains(v3Tag) && !reservedV3Tags.contains(v3Tag) && tagLocKeysAreFree(v3Tag))
		{
			dynamicallyGeneratedTags.emplace(v3Tag);
			if (locKeys)
			{
				locKeys->addKey(v3Tag);
				locKeys->addKey(v3Tag + "_ADJ");
			}
			return v3Tag;
		}
	}

	// 8640 generated tags and none free. That's not bad input any more, there's no sane output left to make.
	throw std::runtime_error("Ran out of valid generated V3 tags.");
}

bool mappers::CountryMapper::tagLocKeysAreFree(const std::string& v3Tag) const
{
	return !locKeys || (locKeys->isFree(v3Tag) && locKeys->isFree(v3Tag + "_ADJ"));
}

bool mappers::CountryMapper::tagIsAlreadyAssigned(const std::string& v3Tag) const
{
	return v3TagToEU5TagMap.contains(v3Tag) || unmappedV3Tags.contains(v3Tag);
}

std::optional<std::string> mappers::CountryMapper::getV3Tag(const std::string& eu5Tag) const
{
	// EU5's pseudo-countries (DUMMY, pirates, mercenaries) never get this far: EU5::CountryManager::filterDeadNations drops them.

	if (eu5TagToV3TagMap.contains(eu5Tag))
		return eu5TagToV3TagMap.at(eu5Tag);

	return std::nullopt;
}

std::optional<std::string> mappers::CountryMapper::getEU5Tag(const std::string& v3Tag) const
{
	if (v3TagToEU5TagMap.contains(v3Tag))
		return v3TagToEU5TagMap.at(v3Tag);

	return std::nullopt;
}

std::string mappers::CountryMapper::assignV3TagToEU5Country(const std::shared_ptr<EU5::Country>& country)
{
	// Is this country already mapped?
	const auto& eu5Tag = country->getTag();
	if (eu5TagToV3TagMap.contains(eu5Tag))
		return eu5TagToV3TagMap.at(eu5Tag);

	// The first rule whose tag or English name matches decides.
	const auto& eu5Name = country->getName("english");
	for (const auto& rule: countryMappingRules)
		if (rule.getEU5Tag() == eu5Tag || rule.getName() == eu5Name)
			return mapToTag(eu5Tag, rule.getV3Tag());

	// No rules match. Generate, file and wrap it up.
	return mapToTag(eu5Tag, std::nullopt);
}

std::string mappers::CountryMapper::mapToTag(const std::string& eu5Tag, const std::optional<std::string>& v3Tag)
{
	std::string newTag;
	if (v3Tag)
	{
		if (tagIsAlreadyAssigned(*v3Tag)) // is it taken already?
			newTag = generateNewTag();
		else if (reservedV3Tags.contains(*v3Tag)) // Decentralized World owns it, or vanilla keeps it for dynamic countries.
		{
			Log(LogLevel::Warning) << "Country mapping for " << eu5Tag << " points to reserved tag " << *v3Tag << ". Generating a new one.";
			newTag = generateNewTag();
		}
		else
			newTag = *v3Tag;
	}
	else
	{
		newTag = generateNewTag();
	}
	eu5TagToV3TagMap.emplace(eu5Tag, newTag);
	v3TagToEU5TagMap.emplace(newTag, eu5Tag);

	return newTag;
}

std::string mappers::CountryMapper::requestNewV3Tag()
{
	auto newTag = generateNewTag();
	unmappedV3Tags.emplace(newTag);
	return newTag;
}

void mappers::CountryMapper::relink(const std::string& eu5tag, const std::string& currentTag, const std::string& newTag)
{
	if (!eu5TagToV3TagMap.contains(eu5tag))
	{
		// Nothing to relink, and going on would ask the map for a key it doesn't have.
		Log(LogLevel::Warning) << "Relinking eu5 tag " + eu5tag + " failed, it was never linked!";
		return;
	}

	eu5TagToV3TagMap.at(eu5tag) = newTag;
	v3TagToEU5TagMap.erase(currentTag);
	v3TagToEU5TagMap.emplace(newTag, eu5tag);
}
