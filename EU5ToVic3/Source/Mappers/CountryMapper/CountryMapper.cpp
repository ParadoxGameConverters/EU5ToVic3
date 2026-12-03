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
		countryMappingRules.emplace_back(newMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::CountryMapper::tagIsDynamic(const std::string& tag) const
{
	if (tag.size() < 3) // A shorter tag is certainly dynamic. Also probably illegal but that isn't our problem.
		return true;

	if (dynamicallyGeneratedTags.contains(tag))
		return true;

	// Generally a strong check for colonial tags, eg. C04. Can be used for other purposes.
	// Mangled saves can carry non-ascii tags, and is* functions don't take kindly to negative chars.
	return isalpha(static_cast<unsigned char>(tag[0])) && isdigit(static_cast<unsigned char>(tag[1])) && isdigit(static_cast<unsigned char>(tag[2]));
}

bool mappers::CountryMapper::tagIsNonCanon(const std::string& tag) const
{
	if (tag.size() < 3) // A shorter tag is certainly non-canon. Also probably illegal but that isn't our problem.
		return true;

	if (dynamicallyGeneratedTags.contains(tag))
		return true;

	// A truism for non-canon countries, generally both dynamic C04, and converter-generated (by CK3toEU4), eg. Z0A, Y0B..
	return isalpha(static_cast<unsigned char>(tag[0])) && isdigit(static_cast<unsigned char>(tag[1])) && isalnum(static_cast<unsigned char>(tag[2]));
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

		if (!tagIsAlreadyAssigned(v3Tag) && !knownVanillaV3Tags.contains(v3Tag) && !reservedV3Tags.contains(v3Tag))
		{
			dynamicallyGeneratedTags.emplace(v3Tag);
			return v3Tag;
		}
	}

	// 8640 generated tags and none free. That's not bad input any more, there's no sane output left to make.
	throw std::runtime_error("Ran out of valid generated V3 tags.");
}

bool mappers::CountryMapper::tagIsAlreadyAssigned(const std::string& v3Tag) const
{
	return v3TagToEU5TagMap.contains(v3Tag) || unmappedV3Tags.contains(v3Tag);
}

std::optional<std::string> mappers::CountryMapper::getV3Tag(const std::string& eu5Tag) const
{
	// EU4ToVic3 overrode EU4's REB/PIR/NAT pseudo-tags into REB here.
	// TODO: EU5 - check whether EU5 saves carry rebel-like pseudo-countries and override them here if so.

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

std::optional<std::string> mappers::CountryMapper::getFlagCode(const std::string& v3Tag) const
{
	if (v3FlagCodes.contains(v3Tag))
		return v3FlagCodes.at(v3Tag);

	return std::nullopt;
}

std::string mappers::CountryMapper::assignV3TagToEU5Country(const std::shared_ptr<EU5::Country>& country)
{
	// Is this country already mapped?
	const auto& eu5Tag = country->getTag();
	if (eu5TagToV3TagMap.contains(eu5Tag))
		return eu5TagToV3TagMap.at(eu5Tag);

	// prep filtering details.
	const auto& eu5Name = country->getName("english");
	const auto& countryFlags = country->getFlags();
	const auto& countryReforms = country->getReforms();

	// and start poking rules.
	for (const auto& rule: countryMappingRules)
	{
		// Do we have blocking flags or reforms?
		const bool flagLock = existsLocks(rule.getFlags(), countryFlags);
		const bool reformLock = existsLocks(rule.getReforms(), countryReforms);

		// are we clear?
		if (flagLock || reformLock) // either blocks, we're failing.
			continue;

		// Only do name and tag if there's something to be done here.
		if (rule.getName() || rule.getEU5Tag())
		{
			// Do we have a blocking name or blocking tag?
			const auto nameBlock = existsBlock(rule.getName(), eu5Name);
			const auto tagBlock = existsBlock(rule.getEU5Tag(), eu5Tag);

			// are we clear?
			if ((!nameBlock || *nameBlock) && (!tagBlock || *tagBlock)) // to continue we need either one of these BOTH existing and not blocking.
				continue;
		}

		// file a relation and wrap up.
		return mapToTag(eu5Tag, rule.getV3Tag(), rule.getFlagCode());
	}

	// No rules match. Generate, file and wrap it up.
	return mapToTag(eu5Tag, std::nullopt, std::nullopt);
}

bool mappers::CountryMapper::existsLocks(const std::set<std::string>& ruleLocks, const std::set<std::string>& countryKeys)
{
	bool locker = false;
	if (!ruleLocks.empty())
	{
		locker = true;
		for (const auto& lock: ruleLocks)
			if (countryKeys.contains(lock))
			{
				locker = false;
				break;
			}
	}
	return locker;
}

std::optional<bool> mappers::CountryMapper::existsBlock(const std::optional<std::string>& ruleString, const std::string& countryString)
{
	if (!ruleString)
		return std::nullopt;
	if (*ruleString == countryString)
		return false;
	return true;
}

std::string mappers::CountryMapper::mapToTag(const std::string& eu5Tag, const std::optional<std::string>& v3Tag, const std::optional<std::string>& flagCode)
{
	std::string newTag;
	if (v3Tag)
	{
		if (tagIsAlreadyAssigned(*v3Tag)) // it it taken already?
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
	if (flagCode)
		v3FlagCodes.emplace(newTag, *flagCode);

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
		// EU4ToVic3 complained here and then went on to .at() a missing key. We complain and bail.
		Log(LogLevel::Warning) << "Relinking eu5 tag " + eu5tag + " failed, it was never linked!";
		return;
	}

	eu5TagToV3TagMap.at(eu5tag) = newTag;
	v3TagToEU5TagMap.erase(currentTag);
	v3TagToEU5TagMap.emplace(newTag, eu5tag);
	if (v3FlagCodes.contains(currentTag))
	{
		v3FlagCodes.emplace(newTag, v3FlagCodes.at(currentTag));
		v3FlagCodes.erase(currentTag);
	}
}
