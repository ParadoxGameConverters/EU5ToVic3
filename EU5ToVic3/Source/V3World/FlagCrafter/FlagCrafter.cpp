#include "FlagCrafter.h"
#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "FlagNameLoader/FlagNameLoader.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include <numeric>
#include <regex>

extern commonItems::Color::Factory laFabricaDeColor;

namespace
{
[[nodiscard]] V3::EmblemInstance translateInstance(const EU5::EmblemInstance& eu5Instance)
{
	V3::EmblemInstance instance;
	instance.position = eu5Instance.getPosition();
	instance.scale = eu5Instance.getScale();
	instance.offset = eu5Instance.getOffset();
	instance.rotation = eu5Instance.getRotation();
	instance.depth = eu5Instance.getDepth();
	return instance;
}

[[nodiscard]] int getAgeNumber(const std::string& age)
{
	// age_3_discovery -> 3. Unknown or modded ages count as the first.
	static const std::regex ageRegex(R"(age_(\d+)_.*)");
	if (std::smatch match; std::regex_match(age, match, ageRegex))
		return std::stoi(match[1].str());
	return 1;
}

[[nodiscard]] std::string toRgbLiteral(const commonItems::Color& color)
{
	const auto [r, g, b] = color.getRgbComponents();
	return "rgb { " + std::to_string(r) + " " + std::to_string(g) + " " + std::to_string(b) + " }";
}
} // namespace

void V3::FlagCrafter::loadAvailableFlags(const commonItems::ModFilesystem& modFS)
{
	Log(LogLevel::Info) << "-> Loading Available Flags.";

	FlagNameLoader coaNameLoader;
	coaNameLoader.loadKnownFlags(modFS, "common/coat_of_arms/coat_of_arms");
	knownFlags = coaNameLoader.getKnownFlags();
	FlagNameLoader flagDefinitionNameLoader;
	flagDefinitionNameLoader.loadKnownFlags(modFS, "common/flag_definitions");
	knownFlagLists = flagDefinitionNameLoader.getKnownFlags();

	for (const auto& folder: {"patterns", "colored_emblems", "textured_emblems"})
		for (const auto& file: modFS.GetAllFilesInFolder(std::string("gfx/coat_of_arms/") + folder))
			knownTextures[folder].emplace(file.filename().string());

	Log(LogLevel::Info) << "<> Loaded " << knownFlags.size() << " coats of arms, " << knownFlagLists.size() << " flag definition lists and "
							  << knownTextures["patterns"].size() + knownTextures["colored_emblems"].size() + knownTextures["textured_emblems"].size() << " textures.";
}

void V3::FlagCrafter::distributeAvailableFlags(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const mappers::CountryMapper& countryMapper,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
	 const commonItems::Color::Factory& eu5ColorFactory,
	 const std::string& currentAge,
	 const date& currentDate)
{
	Log(LogLevel::Info) << "-> Distributing Available Flags.";

	EU5::CoAContext baseContext;
	baseContext.age = getAgeNumber(currentAge);
	baseContext.currentDate = currentDate;

	auto vanillaCounter = 0;
	auto flagCodeCounter = 0;
	auto eu5Counter = 0;
	auto variantCounter = 0;
	auto generatedEU5Counter = 0;
	auto generatedCounter = 0;
	std::vector<std::shared_ptr<Country>> generatedColonies;

	for (const auto& [tag, country]: countries)
	{
		// are we already set?
		if (knownFlagLists.contains(tag) || knownFlags.contains(tag))
		{
			++vanillaCounter;
			continue;
		}

		// do we have a flagcode? That'd be super helpful.
		if (const auto& flagCode = countryMapper.getFlagCode(tag); flagCode && tryAssigningFlagViaValue(country, *flagCode))
		{
			++flagCodeCounter;
			continue;
		}

		// Can we use EU5 flag?
		if (tryAssigningEU5Flag(country, coatOfArmsLoader, flagDefinitionLoader, eu5ColorFactory, baseContext))
		{
			++eu5Counter;
			variantCounter += static_cast<int>(country->getFlags().size()) - 1;
			continue;
		}

		// Nothing to go on. Make something up. EU5 itself rolls its dynamic countries' (AAA20, ACA31) coats from template lists at runtime and
		// never saves them, so for those this is the expected road, not a failure.
		craftCustomFlag(country);
		if (const auto& sourceCountry = country->getSourceCountry(); sourceCountry)
		{
			Log(LogLevel::Debug) << tag << " (EU5 " << sourceCountry->getTag() << ") has no coat of arms we can carry over. Making one up.";
			++generatedEU5Counter;
			if (sourceCountry->isColony())
				generatedColonies.emplace_back(country);
		}
		else
		{
			++generatedCounter;
		}
	}

	// EU5 flies its colonies' flags with their overlord's in the canton. So do we, once every overlord has its own flag.
	auto cantonCounter = 0;
	for (const auto& colony: generatedColonies)
	{
		const auto& overlordItr = countries.find(colony->getOverlord());
		if (overlordItr == countries.end())
			continue;
		std::string overlordCoA;
		if (const auto& flagItr = overlordItr->second->getFlags().find(Default); flagItr != overlordItr->second->getFlags().end())
			overlordCoA = flagItr->second;
		else if (knownFlags.contains(overlordItr->first))
			overlordCoA = overlordItr->first;
		if (overlordCoA.empty() || !coatsOfArms.contains("converter_" + colony->getTag()))
			continue;

		CoatOfArms canton;
		canton.parent = overlordCoA;
		canton.instances.emplace_back(EmblemInstance{{}, {0.5, 0.5}, {0.0, 0.0}, std::nullopt, std::nullopt});
		coatsOfArms.at("converter_" + colony->getTag()).subs.emplace_back(canton);
		++cantonCounter;
	}

	Log(LogLevel::Info) << "<> Distributed flags for " << countries.size() << " countries: " << vanillaCounter << " keep vanilla flags, " << flagCodeCounter
							  << " via flag codes, " << eu5Counter << " carry their EU5 coat of arms (plus " << variantCounter << " government variants), "
							  << generatedEU5Counter + generatedCounter << " got a generated one (" << generatedEU5Counter
							  << " of them EU5 countries without a usable coat, " << cantonCounter << " colonies with their overlord's in the canton).";
	Log(LogLevel::Info) << "<> Wrote up " << coatsOfArms.size() << " coats of arms. EU5 textures Vic3 lacks: " << renamedTextures
							  << " are Vic3's own under another extension, " << substitutedTextures << " got a stand-in from coa_substitutions.txt, "
							  << fallbackTextures << " had none and fell back to a plain one. " << convertedColors << " colors spelled out as rgb.";
}

void V3::FlagCrafter::loadSubstitutionRules(const std::filesystem::path& filePath)
{
	coaSubstitutionMapper.loadMappingRules(filePath);
}

void V3::FlagCrafter::loadSubstitutionRules(std::istream& theStream)
{
	coaSubstitutionMapper.loadMappingRules(theStream);
}

bool V3::FlagCrafter::tryAssigningFlagViaValue(const std::shared_ptr<Country>& country, const std::string& value) const
{
	if (!knownFlags.contains(value))
		return false;
	country->addFlag(Default, value);
	return true;
}

bool V3::FlagCrafter::tryAssigningEU5Flag(const std::shared_ptr<Country>& country,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
	 const commonItems::Color::Factory& eu5ColorFactory,
	 const EU5::CoAContext& baseContext)
{
	// Do we have EU5 nation and does it have a flag?
	const auto& sourceCountry = country->getSourceCountry();
	if (!sourceCountry)
		return false;

	const auto& flagKey = sourceCountry->getFlagKey().empty() ? sourceCountry->getTag() : sourceCountry->getFlagKey();
	auto context = baseContext;
	context.governmentType = sourceCountry->getGovernmentType();
	context.countryRank = sourceCountry->getCountryRank();

	// The game: valid definition from the list of that name, or the flag key itself as the coat. We add the tag, for broken saves.
	std::optional<std::string> coaKey;
	std::string eu5Key;
	for (const auto& candidate: {flagDefinitionLoader.getCoAKey(flagKey, context).value_or(flagKey), flagKey, sourceCountry->getTag()})
	{
		coaKey = importEU5CoA(candidate, coatOfArmsLoader, eu5ColorFactory);
		if (coaKey)
		{
			eu5Key = candidate;
			break;
		}
	}
	if (!coaKey)
		return false;
	country->addFlag(Default, *coaKey);

	// Would EU5 fly something else for another government? Then so will Vic3.
	for (const auto& [government, flagType]:
		 std::vector<std::pair<std::string, FLAGTYPE>>{{"republic", Republic}, {"monarchy", Monarchy}, {"theocracy", Theocracy}})
	{
		if (government == context.governmentType)
			continue;
		auto variantContext = context;
		variantContext.governmentType = government;
		const auto& variantKey = flagDefinitionLoader.getCoAKey(flagKey, variantContext);
		if (!variantKey || *variantKey == eu5Key)
			continue;
		if (const auto& variantCoA = importEU5CoA(*variantKey, coatOfArmsLoader, eu5ColorFactory); variantCoA)
			country->addFlag(flagType, *variantCoA);
	}

	return true;
}

void V3::FlagCrafter::craftCustomFlag(const std::shared_ptr<Country>& country)
{
	// Something plain but stable: the same tag gets the same flag on every run. Map color on a solid field with a simple charge in white or
	// black, or a bicolor of the two.
	const auto& tag = country->getTag();
	const auto index = std::accumulate(tag.begin(), tag.end(), 0u, [](const unsigned int sum, const char character) {
		return sum * 31u + static_cast<unsigned char>(character);
	});

	commonItems::Color fieldColor(
		 std::array{static_cast<int>(index * 67 % 200 + 30), static_cast<int>(index * 131 % 200 + 30), static_cast<int>(index * 29 % 200 + 30)});
	if (country->getProcessedData().color)
		fieldColor = *country->getProcessedData().color;
	const auto [r, g, b] = fieldColor.getRgbComponents();
	const auto bright = 0.299 * r + 0.587 * g + 0.114 * b > 140;
	std::string chargeColor = bright ? "black" : "white";
	if (laFabricaDeColor.getRegisteredColors().contains(chargeColor))
		chargeColor = "\"" + chargeColor + "\"";
	else
		chargeColor = bright ? "rgb { 0 0 0 }" : "rgb { 255 255 255 }";

	CoatOfArms coa;
	coa.colors["color1"] = toRgbLiteral(fieldColor);
	coa.colors["color2"] = chargeColor;

	std::vector<std::string> bicolors;
	for (const auto& pattern: {"pattern_vertical_split_01.tga", "pattern_horizontal_split_01.tga"})
		if (knownTextures["patterns"].contains(pattern))
			bicolors.emplace_back(pattern);
	std::vector<std::string> charges;
	for (const auto& charge: {"ce_circle.dds", "ce_star_05.dds", "ce_saltire.dds", "ce_bend_dexter.dds", "ce_chevron.dds", "ce_border_thin.dds"})
		if (knownTextures["colored_emblems"].contains(charge))
			charges.emplace_back(charge);

	const auto pick = index % (bicolors.size() + charges.size() + 1);
	if (pick < bicolors.size())
	{
		coa.pattern = bicolors[pick];
	}
	else
	{
		coa.pattern = getFallbackPattern();
		if (pick - bicolors.size() < charges.size())
		{
			Emblem charge;
			charge.texture = charges[pick - bicolors.size()];
			charge.colors["color1"] = "color2";
			charge.colors["color2"] = "color2";
			if (charge.texture == "ce_circle.dds" || charge.texture == "ce_star_05.dds")
				charge.instances.emplace_back(EmblemInstance{{0.5, 0.5}, {0.5, 0.5}, {}, std::nullopt, std::nullopt});
			coa.coloredEmblems.emplace_back(charge);
		}
	}

	const auto coaKey = "converter_" + tag;
	coatsOfArms[coaKey] = coa;
	country->addFlag(Default, coaKey);
}

std::optional<std::string> V3::FlagCrafter::importEU5CoA(const std::string& eu5Key,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const commonItems::Color::Factory& eu5ColorFactory)
{
	const auto coaKey = "eu5_" + eu5Key;
	if (coatsOfArms.contains(coaKey))
		return coaKey;
	if (failedCoAs.contains(eu5Key))
		return std::nullopt;
	if (coAsInProgress.contains(eu5Key))
	{
		Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " is its own ancestor. Cutting the knot.";
		return std::nullopt;
	}

	const auto& eu5CoA = coatOfArmsLoader.getCoatOfArms(eu5Key);
	if (!eu5CoA)
	{
		failedCoAs.emplace(eu5Key);
		return std::nullopt;
	}

	coAsInProgress.emplace(eu5Key);
	auto coa = translateCoA(*eu5CoA, eu5Key, coatOfArmsLoader, eu5ColorFactory);
	coAsInProgress.erase(eu5Key);

	// A top-level coat needs a field to paint on.
	if (coa.pattern.empty() && coa.parent.empty())
		coa.pattern = getFallbackPattern();

	coatsOfArms[coaKey] = coa;
	return coaKey;
}

V3::CoatOfArms V3::FlagCrafter::translateCoA(const EU5::CoatOfArms& eu5CoA,
	 const std::string& eu5Key,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const commonItems::Color::Factory& eu5ColorFactory)
{
	CoatOfArms coa;

	if (!eu5CoA.getPattern().empty())
	{
		if (const auto& pattern = translateTexture("patterns", eu5CoA.getPattern()); pattern)
		{
			coa.pattern = *pattern;
		}
		else
		{
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " has pattern " << eu5CoA.getPattern()
										  << " that Vic3 lacks and coa_substitutions.txt doesn't know. Using " << getFallbackPattern() << ".";
			coa.pattern = getFallbackPattern();
		}
	}

	for (const auto& [colorKey, color]: eu5CoA.getColors())
		if (const auto& v3Color = translateColor(color, eu5ColorFactory); v3Color)
			coa.colors.emplace(colorKey, *v3Color);
		else
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " has " << colorKey << " " << color << " that's no color we know. Leaving it to Vic3.";

	// Emblems nobody has a stand-in for (a removed mod's, usually) become a plain Vic3 charge in the same spot - a textured one too, as a colored
	// charge in color2 so it stands out from the field. Only if Vic3 has no plain charge either does the emblem go. A coat with a hole is
	// better than a coat with an error.
	auto translateEmblem = [this, &eu5Key, &eu5ColorFactory, &coa](const EU5::Emblem& eu5Emblem, const std::string& folder) {
		if (eu5Emblem.getTexture().empty())
			return;
		Emblem emblem;
		auto* target = folder == "textured_emblems" ? &coa.texturedEmblems : &coa.coloredEmblems;
		if (const auto& texture = translateTexture(folder, eu5Emblem.getTexture()); texture)
		{
			emblem.texture = *texture;
			for (const auto& [colorKey, color]: eu5Emblem.getColors())
				if (const auto& v3Color = translateColor(color, eu5ColorFactory); v3Color)
					emblem.colors.emplace(colorKey, *v3Color);
		}
		else if (const auto& fallbackEmblem = getFallbackEmblem(); fallbackEmblem)
		{
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " has emblem " << eu5Emblem.getTexture()
										  << " that Vic3 lacks and coa_substitutions.txt doesn't know. Drawing " << *fallbackEmblem << " instead.";
			emblem.texture = *fallbackEmblem;
			if (folder == "textured_emblems")
			{
				emblem.colors.emplace("color1", "color2");
				target = &coa.coloredEmblems;
			}
			else
			{
				for (const auto& [colorKey, color]: eu5Emblem.getColors())
					if (const auto& v3Color = translateColor(color, eu5ColorFactory); v3Color)
						emblem.colors.emplace(colorKey, *v3Color);
			}
		}
		else
		{
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " has emblem " << eu5Emblem.getTexture()
										  << " that Vic3 lacks, and Vic3 has no plain emblem to draw instead. Dropping it.";
			return;
		}
		emblem.mask = eu5Emblem.getMask();
		for (const auto& instance: eu5Emblem.getInstances())
			emblem.instances.emplace_back(translateInstance(instance));
		target->emplace_back(emblem);
	};
	for (const auto& eu5Emblem: eu5CoA.getTexturedEmblems())
		translateEmblem(eu5Emblem, "textured_emblems");
	for (const auto& eu5Emblem: eu5CoA.getColoredEmblems())
		translateEmblem(eu5Emblem, "colored_emblems");

	for (const auto& eu5Sub: eu5CoA.getSubs())
	{
		auto sub = translateCoA(*eu5Sub, eu5Key, coatOfArmsLoader, eu5ColorFactory);
		if (sub.parent.empty() && sub.pattern.empty() && sub.texturedEmblems.empty() && sub.coloredEmblems.empty() && sub.subs.empty())
			continue; // Nothing left to draw.
		coa.subs.emplace_back(sub);
	}

	for (const auto& instance: eu5CoA.getInstances())
		coa.instances.emplace_back(translateInstance(instance));

	// Parents are coats in their own right, and travel with us.
	if (!eu5CoA.getParent().empty())
	{
		if (const auto& parent = importEU5CoA(eu5CoA.getParent(), coatOfArmsLoader, eu5ColorFactory); parent)
			coa.parent = *parent;
		else
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " wants parent " << eu5CoA.getParent() << ", which we can't carry over. Dropping it.";
	}

	return coa;
}

std::optional<std::string> V3::FlagCrafter::findKnownTexture(const std::string& folder, const std::string& texture) const
{
	const auto& folderItr = knownTextures.find(folder);
	if (folderItr == knownTextures.end())
		return std::nullopt;
	if (folderItr->second.contains(texture))
		return texture;
	const auto stem = std::filesystem::path(texture).stem().string();
	for (const auto& knownTexture: folderItr->second)
		if (std::filesystem::path(knownTexture).stem().string() == stem)
			return knownTexture;
	return std::nullopt;
}

std::optional<std::string> V3::FlagCrafter::translateTexture(const std::string& folder, const std::string& texture)
{
	if (texture.empty())
		return std::nullopt;
	if (const auto& folderItr = resolvedTextures.find(folder); folderItr != resolvedTextures.end())
		if (const auto& textureItr = folderItr->second.find(texture); textureItr != folderItr->second.end())
			return textureItr->second;

	// We never bring EU5's own pictures along. Vic3 has it, or a stand-in, or nothing.
	auto& resolved = resolvedTextures[folder][texture];

	// Vic3 has it? Lovely. Same texture in another format (EU5's pattern_solid.dds is Vic3's pattern_solid.tga) is just as lovely.
	if (const auto& known = findKnownTexture(folder, texture); known)
	{
		if (*known != texture)
			++renamedTextures;
		resolved = known;
		return resolved;
	}

	// Someone picked a Vic3 stand-in for it.
	if (const auto& substitute = coaSubstitutionMapper.getVic3Texture(folder, texture); substitute)
	{
		if (const auto& known = findKnownTexture(folder, *substitute); known)
		{
			++substitutedTextures;
			resolved = known;
			return resolved;
		}
		Log(LogLevel::Warning) << "coa_substitutions.txt swaps " << folder << " " << texture << " for " << *substitute
									  << ", which Vic3 doesn't have. Check the file, ignoring that line.";
	}

	++fallbackTextures;
	return std::nullopt;
}

std::optional<std::string> V3::FlagCrafter::translateColor(const std::string& color, const commonItems::Color::Factory& eu5ColorFactory)
{
	static const std::regex colorReference(R"(color\d)");

	// rgb { 1 2 3 } and color2 mean the same in both games.
	if (color.starts_with("rgb") || std::regex_match(color, colorReference))
		return color;
	// So do Vic3's own named colors - "red" stays Vic3's red, to sit right with the rest of Vic3's flags.
	if (laFabricaDeColor.getRegisteredColors().contains(color))
		return "\"" + color + "\"";
	// For the rest, EU5 knows what they are.
	if (eu5ColorFactory.getRegisteredColors().contains(color))
	{
		++convertedColors;
		return toRgbLiteral(eu5ColorFactory.getColor(color));
	}
	return std::nullopt;
}

std::string V3::FlagCrafter::getFallbackPattern() const
{
	if (const auto& patterns = knownTextures.find("patterns"); patterns != knownTextures.end() && !patterns->second.empty())
	{
		if (patterns->second.contains("pattern_solid.tga"))
			return "pattern_solid.tga";
		return *patterns->second.begin();
	}
	return "pattern_solid.tga"; // Vic3 without patterns is not a Vic3 we can help.
}

std::optional<std::string> V3::FlagCrafter::getFallbackEmblem() const
{
	// A roundel says nothing about anyone, which is what we want from a stand-in for a stand-in.
	for (const auto& emblem: {"ce_circle.dds", "ce_shield_heater.dds", "ce_star_05.dds"})
		if (const auto& known = findKnownTexture("colored_emblems", emblem); known)
			return known;
	return std::nullopt;
}
