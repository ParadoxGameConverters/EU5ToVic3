#include "CultureMapper.h"
#include "ClayManager/ClayManager.h"
#include "ClayManager/State/State.h"
#include "ClayManager/State/SubState.h"
#include "CommonRegexes.h"
#include "CultureDefinitionLoader/CultureDefinitionLoader.h"
#include "CultureLoader/CultureLoader.h"
#include "CultureTraitMapper/CultureTraitMapper.h"
#include "Loaders/SuperRegionLoader/V3SuperRegion.h"
#include "LocalizationLoader/EU5LocalizationLoader.h"
#include "Log.h"
#include "NameListLoader/NameListLoader.h"
#include "NameListMapper/NameListMapper.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "TraitDefinitionLoader/TraitDefinitionLoader.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <numeric>
#include <ranges>
#include <sstream>

namespace
{
std::string normalizeString(const std::string& input)
{
	// Loc keys take letters, digits, underscores and dashes. Whatever else survives normalizing (Chṳ̂n comes out as Ch0^n) becomes an underscore.
	auto toReturn = commonItems::normalizeUTF8Path(input);
	std::ranges::replace_if(
		 toReturn,
		 [](const unsigned char c) {
			 return !std::isalnum(c) && c != '_' && c != '-';
		 },
		 '_');
	return toReturn;
}
} // namespace

std::string mappers::CultureMapper::resolveReferences(const std::string& text, const EU5::EU5LocalizationLoader& eu5Locs)
{
	// Some names point elsewhere: name_bernard.walloon_dialect = "$name_bernard$".
	std::string toReturn;
	size_t position = 0;
	while (position < text.size())
	{
		const auto open = text.find('$', position);
		const auto close = open == std::string::npos ? std::string::npos : text.find('$', open + 1);
		if (close == std::string::npos)
		{
			toReturn += text.substr(position);
			break;
		}
		toReturn += text.substr(position, open - position);
		const auto& key = text.substr(open + 1, close - open - 1);
		if (const auto& loc = eu5Locs.getTextForKey(key, "english"); loc && loc->find('$') == std::string::npos)
			toReturn += *loc;
		position = close + 1;
	}
	return toReturn;
}

void mappers::CultureMapper::copyNamePoolNames(mappers::CultureDef& cultureDef, const mappers::NameListEntry& namePool)
{
	cultureDef.commonLastNames.insert(namePool.getDynastyNames().begin(), namePool.getDynastyNames().end());
	cultureDef.nobleLastNames.insert(namePool.getDynastyNames().begin(), namePool.getDynastyNames().end());
	cultureDef.maleCommonFirstNames.insert(namePool.getMaleNames().begin(), namePool.getMaleNames().end());
	cultureDef.maleRegalFirstNames.insert(namePool.getMaleNames().begin(), namePool.getMaleNames().end());
	cultureDef.femaleCommonFirstNames.insert(namePool.getFemaleNames().begin(), namePool.getFemaleNames().end());
	cultureDef.femaleRegalFirstNames.insert(namePool.getFemaleNames().begin(), namePool.getFemaleNames().end());
}

std::string mappers::CultureMapper::localizeName(const std::string& name, const std::vector<std::string>& qualifiers, const EU5::EU5LocalizationLoader& eu5Locs)
{
	// EU5 names are mostly loc keys (name_john), sometimes two keys glued together (name_john.name_george for Johann Georg), and
	// sometimes raw names (Brenner). A key is localized per culture, dialect or language (name_john.german_language), so we ask
	// from the most specific to the least, and settle for the plain key if nobody cares.
	std::string toReturn;
	std::stringstream nameStream(name);
	std::string part;
	while (std::getline(nameStream, part, '.'))
	{
		const auto& text = localizeNamePart(part, qualifiers, eu5Locs);
		if (text.empty())
			continue; // A key nobody localized is no name at all.
		if (!toReturn.empty())
			toReturn += " ";
		toReturn += text;
	}
	return toReturn;
}

std::string mappers::CultureMapper::localizeNamePart(const std::string& part,
	 const std::vector<std::string>& qualifiers,
	 const EU5::EU5LocalizationLoader& eu5Locs)
{
	if (part.empty())
		return {};
	if (part.starts_with("name_"))
		return resolveReferences(localizeNameKey(part, qualifiers, eu5Locs), eu5Locs);

	auto text = part;
	if (text[0] >= 'a' && text[0] <= 'z') // lowborn names are sometimes lowercase.
		text[0] = static_cast<char>(text[0] - 'a' + 'A');
	return text;
}

std::string mappers::CultureMapper::localizeNameKey(const std::string& key,
	 const std::vector<std::string>& qualifiers,
	 const EU5::EU5LocalizationLoader& eu5Locs)
{
	for (const auto& qualifier: qualifiers)
	{
		if (qualifier.empty())
			continue;
		if (const auto& loc = eu5Locs.getTextForKey(key + "." + qualifier, "english"); loc && !loc->empty())
			return *loc;
	}
	if (const auto& loc = eu5Locs.getTextForKey(key, "english"); loc)
		return *loc;
	return {};
}

void mappers::CultureMapper::addEU5Names(mappers::CultureDef& cultureDef,
	 const std::vector<std::string>& names,
	 const std::vector<std::string>& qualifiers,
	 const EU5::EU5LocalizationLoader& eu5Locs,
	 std::set<std::string>& commonTarget,
	 std::set<std::string>& regalTarget)
{
	for (const auto& name: names)
	{
		const auto& text = localizeName(name, qualifiers, eu5Locs);
		if (text.empty())
			continue;
		const auto normName = "eu5_" + normalizeString(text);
		cultureDef.nameLocBlock.emplace(normName, text);
		commonTarget.emplace(normName);
		regalTarget.emplace(normName);
	}
}

bool mappers::CultureMapper::copyEU5Names(mappers::CultureDef& cultureDef,
	 const std::string& eu5CultureName,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::EU5LocalizationLoader& eu5Locs)
{
	// EU5 keeps names on languages, and on dialects if they care to differ. Whatever a dialect doesn't have, it inherits.
	const auto& language = cultureLoader.getLanguage(eu5CultureName);
	if (!language || !cultureLoader.getLanguages().contains(*language))
		return false;
	const auto& languageParser = cultureLoader.getLanguages().at(*language);

	const auto& dialect = cultureLoader.getDialect(eu5CultureName);
	const auto dialectParser = findDialectParser(languageParser, dialect);

	const auto maleNames = dialectFirst(dialectParser.getMaleNames(), languageParser.getMaleNames());
	const auto femaleNames = dialectFirst(dialectParser.getFemaleNames(), languageParser.getFemaleNames());
	const auto dynastyNames = dialectFirst(dialectParser.getDynastyNames(), languageParser.getDynastyNames());
	const auto lowbornNames = dialectFirst(dialectParser.getLowbornNames(), languageParser.getLowbornNames());

	const std::vector<std::string> qualifiers{eu5CultureName, dialect.value_or(""), *language};

	addEU5Names(cultureDef, maleNames, qualifiers, eu5Locs, cultureDef.maleCommonFirstNames, cultureDef.maleRegalFirstNames);
	addEU5Names(cultureDef, femaleNames, qualifiers, eu5Locs, cultureDef.femaleCommonFirstNames, cultureDef.femaleRegalFirstNames);

	// Nobles get dynasties, commoners get lowborn names. Plenty of languages only have one or the other, and then everyone shares.
	std::set<std::string> unused;
	addEU5Names(cultureDef, dynastyNames, qualifiers, eu5Locs, cultureDef.nobleLastNames, unused);
	addEU5Names(cultureDef, lowbornNames, qualifiers, eu5Locs, cultureDef.commonLastNames, unused);
	if (cultureDef.nobleLastNames.empty())
		cultureDef.nobleLastNames = cultureDef.commonLastNames;
	if (cultureDef.commonLastNames.empty())
		cultureDef.commonLastNames = cultureDef.nobleLastNames;

	return !cultureDef.maleCommonFirstNames.empty() || !cultureDef.femaleCommonFirstNames.empty();
}

EU5::LanguageParser mappers::CultureMapper::findDialectParser(const EU5::LanguageParser& languageParser, const std::optional<std::string>& dialect)
{
	// A culture without a (known) dialect speaks the language itself.
	if (!dialect)
		return languageParser;
	const auto& dialectItr = languageParser.getDialects().find(*dialect);
	if (dialectItr == languageParser.getDialects().end())
		return languageParser;
	return *dialectItr->second;
}

std::vector<std::string> mappers::CultureMapper::dialectFirst(const std::vector<std::string>& dialectNames, const std::vector<std::string>& languageNames)
{
	return dialectNames.empty() ? languageNames : dialectNames;
}

void mappers::CultureMapper::importLocalizationForNeoCulture(mappers::CultureDef& newDef,
	 const mappers::ColonialRegionMapping& colony,
	 int colonialCulturesCount)
{
	if (colonialCulturesCount == 1)
	{
		// overwriting everything with preset english. sorry. yup.
		for (auto& loc: newDef.locBlock | std::views::values)
			loc = colony.getAloneName();
	}
	else
	{
		std::string eng;
		if (newDef.locBlock.contains("english"))
			eng = newDef.locBlock.at("english");
		else
		{
			// ??? Don't have english? hmm.
			eng = newDef.name;
		}
		const auto& splitSuffix = colony.getSplitName();
		if (const auto& pos = splitSuffix.find("$PARENT$"); pos != std::string::npos)
		{
			eng = splitSuffix.substr(0, pos) + eng;
			if (splitSuffix.size() > pos + 8)
				eng += splitSuffix.substr(pos + 8, splitSuffix.size());
		}
		for (auto& loc: newDef.locBlock | std::views::values)
			loc = eng;
	}
}

commonItems::Color mappers::CultureMapper::generateCultureColors(const std::string& cultureName, const std::string& saltName)
{
	const auto salt = std::accumulate(saltName.begin(), saltName.end(), 0, [](int sum, const char letter) {
		return sum + static_cast<int>(static_cast<unsigned char>(letter));
	});

	if (cultureName.size() < 3)
		return commonItems::Color{std::array{200, 164, 213}};		  // I just like these numbers.
	int r = (static_cast<int>(cultureName[0]) * 29 + salt) % 256; // should be random enough.
	int g = (static_cast<int>(cultureName[1]) * 17 + salt) % 256;
	int b = (static_cast<int>(cultureName[2]) * 23 + salt) % 256;
	if (r < 50) // make them brighter.
		r += 50;
	if (g < 50)
		g += 50;
	if (b < 50)
		b += 50;
	return commonItems::Color{std::array{r, g, b}};
}

void mappers::CultureMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	markNeoCultureOverrides();
}

void mappers::CultureMapper::loadMappingRules(const std::filesystem::path& fileName)
{
	Log(LogLevel::Info) << "-> Parsing culture mapping rules.";
	registerKeys();
	parseFile(fileName);
	clearRegisteredKeywords();
	markNeoCultureOverrides();
	Log(LogLevel::Info) << "<> " << cultureMapRules.size() << " rules loaded.";
}

void mappers::CultureMapper::loadColonialRules(std::istream& theStream)
{
	colonialRegionMapper.loadMappingRules(theStream);
}

void mappers::CultureMapper::loadColonialRules(const std::filesystem::path& fileName)
{
	colonialRegionMapper.loadMappingRules(fileName);
}

void mappers::CultureMapper::loadWesternizationRules(std::istream& theStream)
{
	westernizationMapper.loadMappingRules(theStream);
}

void mappers::CultureMapper::loadWesternizationRules(const std::filesystem::path& fileName)
{
	westernizationMapper.loadMappingRules(fileName);
}

void mappers::CultureMapper::registerKeys()
{
	registerRegex(R"(@\w+)", [this](const std::string& macro, std::istream& theStream) {
		encounteredMacros.emplace(macro, commonItems::getString(theStream));
	});
	registerKeyword("link", [this](std::istream& theStream) {
		CultureMappingRule rule;
		rule.loadMappingRules(theStream);
		for (const auto& macro: rule.getRequestedMacros())
		{
			if (encounteredMacros.contains(macro))
				rule.loadMappingRules(encounteredMacros.at(macro));
			else
				Log(LogLevel::Warning) << "Culture mapping rule for " << rule.getV3Culture() << " requests unknown macro " << macro << ". Ignoring the macro.";
		}
		// We permit blank mapping rules with only one side for purposes of marking that culture/group with something.
		if (!rule.getCultures().empty() || !rule.getCultureGroups().empty() || !rule.getLanguages().empty() || !rule.getDialects().empty() ||
			 !rule.getV3Culture().empty())
			cultureMapRules.emplace_back(rule);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CultureMapper::cultureMatch(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& eu5culture,
	 const std::string& eu5religion,
	 const std::string& v3state,
	 const std::string& v3ownerTag,
	 bool neoCultureRequest,
	 bool silent)
{
	for (const auto& cultureMappingRule: cultureMapRules)
	{
		// For marking lines, bail immediately.
		if (cultureMappingRule.getV3Culture().empty())
			continue;

		if (!neoCultureRequest)
		{
			if (const auto& possibleMatch =
					  cultureMappingRule.cultureMatch(clayManager, cultureLoader, religionLoader, eu5culture, eu5religion, v3state, v3ownerTag);
				 possibleMatch)
			{
				usedCultures.emplace(*possibleMatch);
				recordCultureMapping(eu5culture, *possibleMatch);
				return *possibleMatch;
			}
		}
		else
		{
			// we want neocultures in a very specific region. General rules don't apply unless they cover our region.
			if (const auto& possibleMatch =
					  cultureMappingRule.cultureRegionalMatch(clayManager, cultureLoader, religionLoader, eu5culture, eu5religion, v3state, v3ownerTag);
				 possibleMatch)
			{
				usedCultures.emplace(*possibleMatch);
				recordCultureMapping(eu5culture, *possibleMatch);
				return *possibleMatch;
			}
		}
	}

	// if this normal culture is already recorded as unmapped, all is well.
	if (!neoCultureRequest && unmappedCultures.contains(eu5culture))
	{
		usedCultures.emplace(eu5culture);
		recordCultureMapping(eu5culture, eu5culture);
		return eu5culture;
	}

	// Is this a normal unmapped culture? We shouldn't be here - it should have been recorded when expanding unless it's not present in
	// EU5 culture definitions, which is bad in itself.
	if (!neoCultureRequest)
	{
		if (!silent)
			Log(LogLevel::Debug) << "Culture " << eu5culture << " in state " << v3state << " matches nothing. It passes through under its own name.";
		unmappedCultures.emplace(eu5culture);
		usedCultures.emplace(eu5culture);
		recordCultureMapping(eu5culture, eu5culture);
		return eu5culture;
	}

	// For neoculture requests we need to consult and potentially expand our global registry.
	return getNeoCultureMatch(eu5culture, v3state, clayManager);
}

void mappers::CultureMapper::recordCultureMapping(const std::string& eu5Culture, const std::string& v3Culture)
{
	eu5ToVic3CultureRecord[eu5Culture].emplace(v3Culture);
}

std::optional<std::string> mappers::CultureMapper::suspiciousCultureMatch(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const std::string& eu5culture,
	 const std::string& eu5religion,
	 const std::string& v3state,
	 const std::string& v3ownerTag)
{
	if (const auto& potentialColony = colonialRegionMapper.getColonyNameForState(v3state, clayManager); potentialColony)
	{
		// this is option 1.
		if (colonyNeoCultureTargets.contains(*potentialColony) && colonyNeoCultureTargets.at(*potentialColony).contains(eu5culture))
		{
			recordCultureMapping(eu5culture, colonyNeoCultureTargets.at(*potentialColony).at(eu5culture));
			return colonyNeoCultureTargets.at(*potentialColony).at(eu5culture);
		}

		// Croatians we never met here still belong with the serbians who did come.
		if (const auto& neoCulture = "neo-" + *potentialColony + "-" + getClosestCultureGroup(eu5culture); neoCultureParents.contains(neoCulture))
		{
			recordCultureMapping(eu5culture, neoCulture);
			return neoCulture;
		}
	}

	// Otherwise, do a straight match at that location.
	return cultureMatch(clayManager, cultureLoader, religionLoader, eu5culture, eu5religion, v3state, v3ownerTag, false, false);
}

bool mappers::CultureMapper::isNeoCultureCandidate(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const std::string& eu5culture,
	 const std::string& v3state) const
{
	// A colonist needs a colony.
	if (v3state.empty() || !colonialRegionMapper.getColonyNameForState(v3state, clayManager))
		return false;

	if (!cultureLoader.containsCulture(eu5culture))
		return false;

	// Without knowing who the natives are, everyone would be a newcomer. Better nobody.
	if (superRegionNativeGroups.empty())
		return false;

	const auto& superRegion = clayManager.getParentSuperRegion(v3state);
	if (!superRegion)
		return false;

	// A newcomer is one whose people weren't around here when the world was made. Any of their groups counts: the chillque are andean
	// like the quechua next door, even though no location starts out chillque.
	const auto& nativesItr = superRegionNativeGroups.find(superRegion->getName());
	if (nativesItr == superRegionNativeGroups.end())
		return true;
	if (nativesItr->second.contains(eu5culture))
		return false;
	if (const auto& groups = cultureLoader.getCultureGroups(eu5culture); groups)
		for (const auto& group: *groups)
			if (nativesItr->second.contains(group))
				return false;
	return true;
}

void mappers::CultureMapper::catalogueNativeCultures(const EU5::CultureLoader& cultureLoader,
	 const ProvinceMapper& provinceMapper,
	 const V3::ClayManager& clayManager)
{
	for (const auto& [location, culture]: cultureLoader.getLocationNativeCultures())
		for (const auto& v3Province: provinceMapper.getV3Provinces(location))
			if (const auto& stateName = clayManager.getProvinceStateName(v3Province); stateName)
				if (const auto& superRegion = clayManager.getParentSuperRegion(*stateName); superRegion)
				{
					auto& natives = superRegionNativeGroups[superRegion->getName()];
					natives.emplace(culture);
					if (const auto& groups = cultureLoader.getCultureGroups(culture); groups)
						natives.insert(groups->begin(), groups->end());
				}

	auto counter = 0;
	for (const auto& groups: superRegionNativeGroups | std::views::values)
		counter += static_cast<int>(groups.size());
	Log(LogLevel::Info) << "<> " << counter << " native cultures and culture groups found at home in " << superRegionNativeGroups.size() << " superregions.";
}

std::string mappers::CultureMapper::getClosestCultureGroup(const std::string& eu5culture) const
{
	if (const auto& groupItr = eu5CultureToClosestGroup.find(eu5culture); groupItr != eu5CultureToClosestGroup.end())
		return groupItr->second;
	return eu5culture;
}

std::string mappers::CultureMapper::getNeoCultureMatch(const std::string& eu5culture, const std::string& v3state, const V3::ClayManager& clayManager)
{
	// Hold. Before we start processing, see if this culture is overridden. If it is, return as is.
	auto overridden = isCultureNeoCulturallyOverridden(eu5culture);
	if (const auto& groupsItr = eu5CultureToGroups.find(eu5culture); groupsItr != eu5CultureToGroups.end())
		for (const auto& group: groupsItr->second)
			if (isCultureNeoCulturallyOverridden(group))
				overridden = true;

	if (overridden)
	{
		// This means we marked this culture as overridden and won't be generating any names or similar.
		unmappedCultures.emplace(eu5culture);
		usedCultures.emplace(eu5culture);
		recordCultureMapping(eu5culture, eu5culture);
		return eu5culture;
	}

	if (v3state.empty()) // possibly pinging a general location.
	{
		unmappedCultures.emplace(eu5culture);
		usedCultures.emplace(eu5culture);
		recordCultureMapping(eu5culture, eu5culture);
		return eu5culture;
	}

	const auto& colony = colonialRegionMapper.getColonyNameForState(v3state, clayManager);
	if (!colony)
	{
		// not uncommon if we don't have defined colonies.
		Log(LogLevel::Warning) << "We don't have a defined colony for " << v3state << "! Can't create neoculture for " << eu5culture;
		unmappedCultures.emplace(eu5culture);
		usedCultures.emplace(eu5culture);
		recordCultureMapping(eu5culture, eu5culture);
		return eu5culture;
	}

	if (colonyNeoCultureTargets.contains(*colony) && colonyNeoCultureTargets.at(*colony).contains(eu5culture))
	{
		recordCultureMapping(eu5culture, colonyNeoCultureTargets.at(*colony).at(eu5culture));
		return colonyNeoCultureTargets.at(*colony).at(eu5culture);
	}

	// One neoculture per colony and culture group. Its names, traits and color come from a parent culture. That's the first culture in,
	// until pickNeoCultureParents finds out who is the most numerous.
	const auto& group = getClosestCultureGroup(eu5culture);
	auto generated = "neo-" + *colony + "-" + group;

	colonyNeoCultureTargets[*colony].emplace(eu5culture, generated);
	neoCultureParents.emplace(generated, std::make_pair(group, eu5culture));
	unmappedCultures.emplace(generated);
	usedCultures.emplace(generated);
	recordCultureMapping(eu5culture, generated);
	return generated;
}

void mappers::CultureMapper::countNeoCulturePeople(const std::string& eu5Culture, const std::string& v3Culture, const double size)
{
	if (neoCultureParents.contains(v3Culture))
		neoCulturePeople[v3Culture][eu5Culture] += size;
}

void mappers::CultureMapper::pickNeoCultureParents()
{
	for (auto& [neoCulture, groupAndParent]: neoCultureParents)
	{
		auto& parent = groupAndParent.second;
		const auto& peopleItr = neoCulturePeople.find(neoCulture);
		if (peopleItr == neoCulturePeople.end()) // nobody lives there, only a country or a character asked for it.
			continue;

		// On a tie, the first culture in remains the parent.
		const auto& people = peopleItr->second;
		const auto firstIn = parent;
		auto most = people.contains(firstIn) ? people.at(firstIn) : 0.0;
		auto total = 0.0;
		for (const auto& [eu5Culture, size]: people)
		{
			total += size;
			if (size > most)
			{
				parent = eu5Culture;
				most = size;
			}
		}
		if (total > 0)
			Log(LogLevel::Debug) << "Neoculture " << neoCulture << " takes after " << parent << ", " << std::lround(most / total * 100)
										<< "% of its people. First in: " << firstIn << ".";
	}
}

void mappers::CultureMapper::expandCulturalMappings(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader)
{
	// We'll simply iterate over all known eu5 cultures, see what maps, and then record what we see for the first time.

	for (const auto& [cultureName, culture]: cultureLoader.getCultures())
	{
		if (!cultureMatch(clayManager, cultureLoader, religionLoader, cultureName, "", "", "", false, true))
			unmappedCultures.emplace(cultureName);
		eu5CultureToGroups.emplace(cultureName, culture.getCultureGroups());
		eu5CultureToClosestGroup.emplace(cultureName, cultureLoader.getClosestCultureGroup(cultureName));
	}

	Log(LogLevel::Info) << "<> Additional " << unmappedCultures.size() << " cultures imported.";
}

void mappers::CultureMapper::loadCultureDefinitions(const commonItems::ModFilesystem& modFS)
{
	CultureDefinitionLoader cultureDefinitionLoader;
	cultureDefinitionLoader.loadDefinitions(modFS);
	v3CultureDefinitions = cultureDefinitionLoader.getDefinitions();
}

void mappers::CultureMapper::loadTraitDefinitions(const commonItems::ModFilesystem& modFS)
{
	TraitDefinitionLoader traitDefinitionLoader;
	traitDefinitionLoader.loadDefinitions(modFS);
	v3TraitDefinitions = traitDefinitionLoader.getDefinitions();
}

void mappers::CultureMapper::generateCultureDefinitions(const std::filesystem::path& nameListsPath,
	 const std::filesystem::path& nameListMapPath,
	 const std::filesystem::path& cultureHeritagesPath,
	 const std::filesystem::path& cultureLanguagesPath,
	 const std::filesystem::path& cultureTraditionsPath,
	 const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 const EU5::EU5LocalizationLoader& eu5Locs)
{
	Log(LogLevel::Info) << "-> Generating culture definitions.";

	NameListLoader nameListLoader;
	nameListLoader.loadNameLists(nameListsPath);
	NameListMapper nameListMapper;
	nameListMapper.loadMappingRules(nameListMapPath);
	CultureTraitMapper cultureTraitMapper;
	cultureTraitMapper.loadMappingRules(cultureHeritagesPath, cultureLanguagesPath, cultureTraditionsPath);

	pickNeoCultureParents();

	// shove existing vanilla defs into the bin.
	const auto& defCount = v3CultureDefinitions.size();
	DefinitionGaps gaps;

	for (const auto& eu5CultureName: usedCultures)
	{
		// do we have a ready definition already?
		if (v3CultureDefinitions.contains(eu5CultureName))
			continue;

		// neocultures need special treatment.
		if (eu5CultureName.starts_with("neo-"))
		{
			if (auto newDef = generateNeoCultureDefinition(eu5CultureName, cultureTraitMapper, nameListMapper, nameListLoader, cultureLoader, eu5Locs, gaps))
				v3CultureDefinitions.emplace(eu5CultureName, *newDef);
			continue;
		}

		if (!cultureLoader.containsCulture(eu5CultureName))
		{
			Log(LogLevel::Debug) << "EU5 cultures don't contain " << eu5CultureName << ". It gets no definition.";
			++gaps.unknown;
			continue;
		}

		// generate a definition and file.
		auto newDef = generateCultureDefinition(eu5CultureName, cultureTraitMapper, nameListMapper, nameListLoader, cultureLoader, eu5Locs, gaps);
		v3CultureDefinitions.emplace(eu5CultureName, newDef);
	}

	borrowMissingLastNames(clayManager, cultureLoader, religionLoader, gaps);
	claimNameKeys();
	Log(LogLevel::Info) << "-> Generated " << v3CultureDefinitions.size() - defCount << " culture definitions.";
	reportDefinitionGaps(gaps);
}

void mappers::CultureMapper::borrowMissingLastNames(const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader,
	 DefinitionGaps& gaps)
{
	auto borrowed = 0;
	for (auto& [cultureName, definition]: v3CultureDefinitions)
	{
		// Cultures already in the game aren't ours to change.
		if (definition.skipExport || !definition.commonLastNames.empty() || !definition.nobleLastNames.empty())
			continue;

		const auto relativeName = findRelatedGameCulture(cultureName, clayManager, cultureLoader, religionLoader);
		if (!relativeName)
		{
			Log(LogLevel::Debug) << "Culture " << cultureName << " has no last names in EU5, and no related Vic3 culture to borrow them from.";
			++gaps.surnameless;
			const auto& firstNames = definition.maleCommonFirstNames.empty() ? definition.femaleCommonFirstNames : definition.maleCommonFirstNames;
			definition.commonLastNames = firstNames;
			definition.nobleLastNames = firstNames;
			continue;
		}
		const auto& relative = v3CultureDefinitions.at(*relativeName);
		definition.commonLastNames = relative.commonLastNames;
		definition.nobleLastNames = relative.nobleLastNames;
		Log(LogLevel::Debug) << "Culture " << cultureName << " has no last names in EU5. Borrowing them from " << *relativeName << ".";
		++borrowed;
	}
	if (borrowed > 0)
		Log(LogLevel::Info) << "<> " << borrowed << " cultures borrowed last names from related Vic3 cultures.";
}

std::optional<std::string> mappers::CultureMapper::findRelatedGameCulture(const std::string& v3CultureName,
	 const V3::ClayManager& clayManager,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::ReligionLoader& religionLoader) const
{
	// Neocultures go by the EU5 culture they came from. Other generated cultures kept their EU5 names.
	const auto& parentsItr = neoCultureParents.find(v3CultureName);
	const auto& eu5CultureName = parentsItr == neoCultureParents.end() ? v3CultureName : parentsItr->second.second;

	for (const auto& rule: cultureMapRules)
	{
		const auto& match = rule.cultureNonRegionalNonReligiousMatch(clayManager, cultureLoader, religionLoader, eu5CultureName, "", "", "");
		if (!match)
			continue;
		const auto& definitionItr = v3CultureDefinitions.find(*match);
		if (definitionItr == v3CultureDefinitions.end() || !definitionItr->second.skipExport)
			continue;
		if (!definitionItr->second.commonLastNames.empty() || !definitionItr->second.nobleLastNames.empty())
			return *match;
	}
	return std::nullopt;
}

void mappers::CultureMapper::claimNameKeys()
{
	if (!locKeys)
		return;
	auto renamed = 0;
	for (auto& definition: v3CultureDefinitions | std::views::values)
	{
		std::map<std::string, std::string> renames;
		for (const auto& key: definition.nameLocBlock | std::views::keys)
			if (const auto& freeKey = locKeys->claim(key); freeKey != key)
				renames.emplace(key, freeKey);
		for (const auto& [key, freeKey]: renames)
		{
			auto node = definition.nameLocBlock.extract(key);
			node.key() = freeKey;
			definition.nameLocBlock.insert(std::move(node));
			for (auto* names: {&definition.maleCommonFirstNames,
						&definition.femaleCommonFirstNames,
						&definition.commonLastNames,
						&definition.nobleLastNames,
						&definition.maleRegalFirstNames,
						&definition.femaleRegalFirstNames,
						&definition.regalLastNames})
				if (names->erase(key))
					names->emplace(freeKey);
			++renamed;
		}
	}
	if (renamed > 0)
		Log(LogLevel::Info) << "<> " << renamed << " names got another key, as theirs would have taken the place of one of the game's texts.";
}

std::optional<mappers::CultureDef> mappers::CultureMapper::generateNeoCultureDefinition(const std::string& neoCultureName,
	 const CultureTraitMapper& cultureTraitMapper,
	 const NameListMapper& nameListMapper,
	 const NameListLoader& nameListLoader,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::EU5LocalizationLoader& eu5Locs,
	 DefinitionGaps& gaps) const
{
	const auto& parentsItr = neoCultureParents.find(neoCultureName);
	if (parentsItr == neoCultureParents.end())
	{
		Log(LogLevel::Warning) << "Neoculture " << neoCultureName << " has no record of its parent culture. Not generating a definition.";
		return std::nullopt;
	}
	const auto& [cultureGroup, actualEU5CultureName] = parentsItr->second;

	ColonialRegionMapping colony;
	std::set<std::string> colonyNeoCultures;
	for (const auto& [colonyName, cultureMap]: colonyNeoCultureTargets)
		for (const auto& targetName: cultureMap | std::views::values)
			if (targetName == neoCultureName)
			{
				if (colonialRegionMapper.getColonialRegions().contains(colonyName))
					colony = colonialRegionMapper.getColonialRegions().at(colonyName);
				for (const auto& neoCulture: cultureMap | std::views::values)
					colonyNeoCultures.emplace(neoCulture);
			}

	auto newDef =
		 generateCultureDefinition(actualEU5CultureName, cultureTraitMapper, nameListMapper, nameListLoader, cultureLoader, eu5Locs, gaps, neoCultureName);
	newDef.name = neoCultureName;
	// The people are named after their group, South Slavic, not after whoever happened to arrive first.
	if (const auto& groupLocs = eu5Locs.getTextInEachLanguage(cultureGroup); groupLocs)
		for (const auto& [language, text]: *groupLocs)
			newDef.locBlock[language] = text;
	importLocalizationForNeoCulture(newDef, colony, static_cast<int>(colonyNeoCultures.size()));
	return newDef;
}

void mappers::CultureMapper::reportDefinitionGaps(const DefinitionGaps& gaps) const
{
	if (gaps.unknown > 0)
		Log(LogLevel::Warning) << gaps.unknown << " cultures in use are unknown to EU5 and get no definition.";
	if (gaps.traitless > 0)
		Log(LogLevel::Warning) << gaps.traitless << " EU5 cultures have no traits in the culture_trait maps.";
	if (gaps.languageless > 0)
		Log(LogLevel::Warning) << gaps.languageless << " EU5 cultures have no language in culture_trait_language_map.txt. They speak Greek.";
	if (gaps.brokenNamePools > 0)
		Log(LogLevel::Warning) << gaps.brokenNamePools << " namepools named in name_list_map.txt don't exist. Their cultures use EU5 names.";
	if (gaps.nameless > 0)
		Log(LogLevel::Warning) << gaps.nameless << " EU5 cultures have no names, in EU5 or in name_list_map.txt. Their people are nameless.";
	if (gaps.surnameless > 0)
		Log(LogLevel::Warning) << gaps.surnameless << " cultures have no last names, in EU5 or in a related Vic3 culture. First names stand in for them.";
	if (gaps.unlocalized > 0)
		Log(LogLevel::Warning) << gaps.unlocalized << " EU5 cultures have no localization in EU5.";

	auto unlinked = 0;
	for (const auto& cultureName: usedCultures)
		if (const auto& definitionItr = v3CultureDefinitions.find(cultureName);
			 definitionItr != v3CultureDefinitions.end() && !westernizationMapper.isLinked(definitionItr->second))
		{
			Log(LogLevel::Debug) << "Culture " << cultureName << " has no traits in westernization.txt.";
			++unlinked;
		}
	if (unlinked > 0)
		Log(LogLevel::Warning) << unlinked << " cultures have no traits in westernization.txt. Their westernization, literacy and industry scores are 0.";
}

void mappers::CultureMapper::injectReligionsIntoCultureDefs(const V3::ClayManager& clayManager)
{
	Log(LogLevel::Info) << "-> Updating primary religions for cultures according to census.";
	std::map<std::string, std::map<std::string, int>> culturalReligionPopSizeMap; // census cache

	for (const auto& state: clayManager.getStates() | std::views::values)
		for (const auto& subState: state->getSubStates())
			for (const auto& pop: subState->getSubStatePops().getPops())
				if (!pop.getCulture().empty() && !pop.getReligion().empty())
					culturalReligionPopSizeMap[pop.getCulture()][pop.getReligion()] += pop.getSize();

	// file census results
	for (const auto& [culture, religionPopSizeMap]: culturalReligionPopSizeMap)
	{
		if (!v3CultureDefinitions.contains(culture)) // uh-huh.
			continue;
		if (religionPopSizeMap.empty())
			continue;
		const auto dominantReligion = std::max_element(std::begin(religionPopSizeMap), std::end(religionPopSizeMap), [](const auto& p1, const auto& p2) {
			return p1.second < p2.second;
		});
		v3CultureDefinitions.at(culture).religion = dominantReligion->first;
	}
	Log(LogLevel::Info) << "<> Update complete.";
}

int mappers::CultureMapper::getWesternizationScoreForCulture(const std::string& cultureName) const
{
	if (!v3CultureDefinitions.contains(cultureName))
	{
		Log(LogLevel::Warning) << "Can't retrieve Westernization for unknown culture: " << cultureName;
		return 0;
	}

	return westernizationMapper.getWesternizationForCulture(v3CultureDefinitions.at(cultureName));
}

int mappers::CultureMapper::getLiteracyScoreForCulture(const std::string& cultureName) const
{
	if (!v3CultureDefinitions.contains(cultureName))
	{
		Log(LogLevel::Warning) << "Can't retrieve Literacy for unknown culture: " << cultureName;
		return 0;
	}

	return westernizationMapper.getLiteracyForCulture(v3CultureDefinitions.at(cultureName));
}

int mappers::CultureMapper::getIndustryScoreForCulture(const std::string& cultureName) const
{
	if (!v3CultureDefinitions.contains(cultureName))
	{
		Log(LogLevel::Warning) << "Can't retrieve Industry for unknown culture: " << cultureName;
		return 0;
	}

	return westernizationMapper.getIndustryForCulture(v3CultureDefinitions.at(cultureName));
}

mappers::CultureDef mappers::CultureMapper::generateCultureDefinition(const std::string& eu5CultureName,
	 const CultureTraitMapper& cultureTraitMapper,
	 const NameListMapper& nameListMapper,
	 const NameListLoader& nameListLoader,
	 const EU5::CultureLoader& cultureLoader,
	 const EU5::EU5LocalizationLoader& eu5Locs,
	 DefinitionGaps& gaps,
	 const std::string& seedName)
{
	CultureDef newDef;
	newDef.name = eu5CultureName;

	// Who are we? EU5 cultures know their groups (several, most unique first), and their language or dialect.
	const auto& groups = cultureLoader.getCultureGroups(eu5CultureName).value_or(std::vector<std::string>{});
	const auto& language = cultureLoader.getLanguage(eu5CultureName).value_or("");
	const auto& dialect = cultureLoader.getDialect(eu5CultureName).value_or("");

	// TRAITS
	if (const auto& traitsblock = cultureTraitMapper.getTraitsForCulture(eu5CultureName, groups, language, dialect); traitsblock)
		applyTraits(newDef, *traitsblock, language, gaps);
	else
	{
		Log(LogLevel::Debug) << "EU5 culture " << eu5CultureName << " (language: " << language << ") has no mapped traits.";
		++gaps.traitless;
	}

	// NAMEPOOLS
	// name_list_map.txt is the exception list. If it has nothing to say, the EU5 language does the talking.
	const auto& nameListMatch = nameListMapper.getNamesForCulture(eu5CultureName, groups, language, dialect);
	const auto namesFound = nameListMatch && copyNameListNames(newDef, *nameListMatch, nameListLoader, gaps);
	if (!namesFound && !copyEU5Names(newDef, eu5CultureName, cultureLoader, eu5Locs))
	{
		Log(LogLevel::Debug) << "EU5 culture " << eu5CultureName << " has no names in EU5 (language: " << language
									<< ") and none in name_list_map.txt. Its people will be nameless.";
		++gaps.nameless;
	}

	// sanities
	if (newDef.ethnicities.empty())
		newDef.ethnicities.emplace("neutral"); // fallback (?)

	// graphics
	if (!newDef.graphics)
		newDef.graphics = "generic";

	// locs
	if (const auto& locMatch = eu5Locs.getTextInEachLanguage(eu5CultureName); !locMatch)
	{
		Log(LogLevel::Debug) << "EU5 culture " << eu5CultureName << " has no localization in EU5.";
		++gaps.unlocalized;
	}
	else
		newDef.locBlock = *locMatch;

	newDef.color = pickCultureColor(eu5CultureName, cultureLoader, seedName);
	return newDef;
}

void mappers::CultureMapper::applyTraits(CultureDef& newDef, const CultureTraitMapping& traits, const std::string& eu5Language, DefinitionGaps& gaps)
{
	newDef.traditions.insert(traits.getTraditions().begin(), traits.getTraditions().end());
	if (!traits.getHeritage().empty())
		newDef.heritage = traits.getHeritage();
	if (!traits.getLanguage().empty())
		newDef.language = traits.getLanguage();
	else
	{
		Log(LogLevel::Debug) << "EU5 culture " << newDef.name << " (language: " << eu5Language
									<< ") has no language in culture_trait_language_map.txt. Speaking Greek.";
		newDef.language = "language_greek";
		++gaps.languageless;
	}
	if (!traits.getEthnicity().empty())
		newDef.ethnicities.emplace(traits.getEthnicity());
	if (!traits.getGraphics().empty())
		newDef.graphics = traits.getGraphics();
}

bool mappers::CultureMapper::copyNameListNames(CultureDef& newDef,
	 const NameListMapping& nameListMatch,
	 const NameListLoader& nameListLoader,
	 DefinitionGaps& gaps)
{
	bool namesFound = false;
	for (const auto& namePool: nameListMatch.getNamePools())
	{
		if (const auto& nameList = nameListLoader.getNameList(namePool); nameList)
		{
			copyNamePoolNames(newDef, *nameList);
			namesFound = true;
		}
		else
		{
			Log(LogLevel::Debug) << "EU5 culture " << newDef.name << " has a namepool " << namePool << " which doesn't exist. Falling back to EU5 names.";
			++gaps.brokenNamePools;
		}
	}
	return namesFound;
}

commonItems::Color mappers::CultureMapper::pickCultureColor(const std::string& eu5CultureName,
	 const EU5::CultureLoader& cultureLoader,
	 const std::string& seedName)
{
	// Neocultures need their own, or the americans would look exactly like the english.
	if (!seedName.empty())
		return generateCultureColors(eu5CultureName, seedName);
	if (const auto& eu5Color = cultureLoader.getColor(eu5CultureName); eu5Color)
		return *eu5Color;
	return generateCultureColors(eu5CultureName, eu5CultureName);
}

bool mappers::CultureMapper::isCultureInHeritageGroup(const std::string& culture, const std::string& heritageGroup) const
{
	if (!v3CultureDefinitions.contains(culture))
		return false;
	const auto& heritage = v3CultureDefinitions.at(culture).heritage;
	return heritage && v3TraitDefinitions.contains(*heritage) && v3TraitDefinitions.at(*heritage).traitGroup == heritageGroup;
}

std::optional<bool> mappers::CultureMapper::doCulturesShareHeritage(const std::string& cultureA, const std::string& cultureB) const
{
	if (!v3CultureDefinitions.contains(cultureA))
		return std::nullopt;

	if (!v3CultureDefinitions.contains(cultureB))
		return std::nullopt;

	if (v3CultureDefinitions.at(cultureA).heritage == v3CultureDefinitions.at(cultureB).heritage)
		return true;

	return false;
}

std::optional<bool> mappers::CultureMapper::doCulturesShareLanguage(const std::string& cultureA, const std::string& cultureB) const
{
	if (!v3CultureDefinitions.contains(cultureA))
		return std::nullopt;

	if (!v3CultureDefinitions.contains(cultureB))
		return std::nullopt;

	if (v3CultureDefinitions.at(cultureA).language == v3CultureDefinitions.at(cultureB).language)
		return true;

	return false;
}

std::optional<bool> mappers::CultureMapper::doCulturesShareTradition(const std::string& cultureA, const std::string& cultureB) const
{
	if (!v3CultureDefinitions.contains(cultureA))
		return std::nullopt;

	if (!v3CultureDefinitions.contains(cultureB))
		return std::nullopt;

	for (const auto& traitA: v3CultureDefinitions.at(cultureA).traditions)
	{
		// Traits we have no definition for, and traits that aren't traditions, don't count.
		if (!v3TraitDefinitions.contains(traitA) || !v3TraitDefinitions.at(traitA).isTradition)
			continue;

		if (v3CultureDefinitions.at(cultureB).traditions.contains(traitA))
			return true;
	}

	return false;
}

bool mappers::CultureMapper::isCultureNeoCulturallyOverridden(const std::string& culture) const
{
	if (eu5OverriddenNeoCultures.contains(culture))
		return true;
	if (eu5OverriddenNeoCultureGroups.contains(culture))
		return true;
	return false;
}

void mappers::CultureMapper::markNeoCultureOverrides()
{
	for (const auto& rule: cultureMapRules)
	{
		if (rule.getNeoCultureOverride())
		{
			for (const auto& culture: rule.getCultures())
				eu5OverriddenNeoCultures.emplace(culture);
			for (const auto& cultureGroup: rule.getCultureGroups())
				eu5OverriddenNeoCultureGroups.emplace(cultureGroup);
		}
	}
}
