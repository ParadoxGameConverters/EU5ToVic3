#include "FlagCrafter.h"
#include "CoatOfArmsLoader/CoatOfArmsLoader.h"
#include "CoatOfArmsLoader/FlagDefinitionLoader.h"
#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "FlagNameLoader/FlagNameLoader.h"
#include "Log.h"
#include "PoliticalManager/Country/Country.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <numeric>
#include <ranges>
#include <regex>

extern commonItems::Color::Factory laFabricaDeColor;

namespace
{
[[nodiscard]] std::string toRgbLiteral(const commonItems::Color& color)
{
	const auto [r, g, b] = color.getRgbComponents();
	return "rgb { " + std::to_string(r) + " " + std::to_string(g) + " " + std::to_string(b) + " }";
}
} // namespace

V3::EmblemInstance V3::FlagCrafter::translateInstance(const EU5::EmblemInstance& eu5Instance)
{
	V3::EmblemInstance instance;
	instance.position = eu5Instance.getPosition();
	instance.scale = eu5Instance.getScale();
	instance.offset = eu5Instance.getOffset();
	instance.rotation = eu5Instance.getRotation();
	instance.depth = eu5Instance.getDepth();
	return instance;
}

int V3::FlagCrafter::getAgeNumber(const std::string& age)
{
	// age_3_discovery -> 3. Unknown or modded ages count as the first.
	static const std::regex ageRegex(R"(age_(\d+)_.*)");
	if (std::smatch match; std::regex_match(age, match, ageRegex))
		return std::stoi(match[1].str());
	return 1;
}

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

void V3::FlagCrafter::loadEU5Textures(const commonItems::ModFilesystem& eu5FS)
{
	// Like the coats themselves, the textures live in EU5's main_menu (and maybe in_game).
	auto counter = 0;
	for (const auto& root: {"main_menu", "in_game"})
		for (const auto& folder: {"patterns", "colored_emblems", "textured_emblems"})
			for (const auto& file: eu5FS.GetAllFilesInFolder(std::string(root) + "/gfx/coat_of_arms/" + folder))
				if (eu5Textures[folder].emplace(file.filename().string(), file).second)
					++counter;
	Log(LogLevel::Info) << "<> Found " << counter << " EU5 coat of arms textures.";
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

	// Once every overlord has its own flag.
	const auto cantonCounter = addOverlordCantons(countries, generatedColonies);

	Log(LogLevel::Info) << "<> Distributed flags for " << countries.size() << " countries: " << vanillaCounter << " keep vanilla flags, " << flagCodeCounter
							  << " via flag codes, " << eu5Counter << " carry their EU5 coat of arms (plus " << variantCounter << " government variants), "
							  << generatedEU5Counter + generatedCounter << " got a generated one (" << generatedEU5Counter
							  << " of them EU5 countries without a usable coat, " << cantonCounter << " colonies with their overlord's in the canton).";
	reportTextures();
}

int V3::FlagCrafter::addOverlordCantons(const std::map<std::string, std::shared_ptr<Country>>& countries, const std::vector<std::shared_ptr<Country>>& colonies)
{
	auto cantonCounter = 0;
	for (const auto& colony: colonies)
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
	return cantonCounter;
}

void V3::FlagCrafter::reportTextures() const
{
	Log(LogLevel::Info) << "<> Wrote up " << coatsOfArms.size() << " coats of arms. EU5 textures Vic3 lacks: " << renamedTextures
							  << " are Vic3's own under another extension, " << copiedTextures << " come along from EU5, " << namedTextures
							  << " got a Vic3 one sharing a word of their name, " << fallbackTextures << " had none and fell back to a plain one. " << convertedColors
							  << " colors spelled out as rgb.";
	if (fallbackTextures > 0)
		Log(LogLevel::Warning)
			 << fallbackTextures
			 << " EU5 textures are in neither Vic3 nor EU5, and share no word with a Vic3 one. Coats of arms that use them got plain stand-ins.";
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
	context.reforms = sourceCountry->getReforms();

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

	// Would EU5 use another coat under another government? Then so will Vic3. The one we use now is the one for our own government.
	for (const auto& [government, flagType]:
		 std::vector<std::pair<std::string, FLAGTYPE>>{{"republic", Republic}, {"monarchy", Monarchy}, {"theocracy", Theocracy}})
	{
		const auto& variantContext = getVariantContext(context, government);
		if (const auto& variantCoA = importVariantCoA(flagKey, eu5Key, variantContext, coatOfArmsLoader, flagDefinitionLoader, eu5ColorFactory); variantCoA)
			country->addFlag(flagType, *variantCoA);
		else if (government == context.governmentType && flagType != Theocracy)
			country->addFlag(flagType, *coaKey);
	}

	addCraftedVariants(country, *coaKey);
	return true;
}

void V3::FlagCrafter::addCraftedVariants(const std::shared_ptr<Country>& country, const std::string& coaKey)
{
	// Vic3's four: a monarchy uses the coat as it is, the rest we craft from it if EU5 has nothing better.
	country->addFlag(Monarchy, coaKey);
	for (const auto flagType: {Republic, Communist, Fascist})
		if (!country->getFlags().contains(flagType))
			if (const auto& variant = craftVariant(flagType, coaKey); variant)
				country->addFlag(flagType, *variant);
}

EU5::CoAContext V3::FlagCrafter::getVariantContext(const EU5::CoAContext& context, const std::string& government)
{
	// Vic3 starts in 1836, and its republics look like EU5's revolutionary ones: a tricolor rather than a medieval civic flag. So the republic
	// asks for the revolutionary_republic reform, and the others leave it out - a revolutionary republic turned monarchy or theocracy
	// doesn't keep the tricolor. Coats with no revolutionary flag fall through to the plain republican one.
	auto variantContext = context;
	variantContext.governmentType = government;
	if (government == "republic")
		variantContext.reforms.emplace("revolutionary_republic");
	else
		variantContext.reforms.erase("revolutionary_republic");
	return variantContext;
}

std::optional<std::string> V3::FlagCrafter::importVariantCoA(const std::string& flagKey,
	 const std::string& eu5Key,
	 const EU5::CoAContext& variantContext,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
	 const commonItems::Color::Factory& eu5ColorFactory)
{
	// The coat EU5 would use there, unless it's the one we use already.
	const auto& variantKey = flagDefinitionLoader.getCoAKey(flagKey, variantContext);
	if (!variantKey || *variantKey == eu5Key)
		return std::nullopt;
	return importEU5CoA(*variantKey, coatOfArmsLoader, eu5ColorFactory);
}

std::optional<std::pair<V3::Emblem, bool>> V3::FlagCrafter::getMainCharge(const CoatOfArms& coa)
{
	// The biggest thing drawn on the coat is what people know it by: a lion, an eagle, a crescent. Bands, crosses and borders divide the field,
	// they're no charges, and there's no telling them apart but by name.
	static const std::regex fieldDivision(
		 R"(.*(color|band|border|stripe|pale|fess|bend|chevron|canton|quarter|split|frame|cross|saltire|gironny|chief|fimbriated|half|third|diagonal|horizontal|vertical|bar).*)");
	std::optional<std::pair<Emblem, bool>> charge;
	auto chargeSize = 0.0;
	for (const auto& [emblems, textured]: {std::pair{&coa.coloredEmblems, false}, std::pair{&coa.texturedEmblems, true}})
		for (const auto& emblem: *emblems)
		{
			if (std::regex_match(emblem.texture, fieldDivision))
				continue;
			auto size = 1.0;
			if (!emblem.instances.empty() && emblem.instances.front().scale.size() == 2)
				size = std::abs(emblem.instances.front().scale[0] * emblem.instances.front().scale[1]);
			if (!charge || size > chargeSize)
			{
				charge = std::pair{emblem, textured};
				chargeSize = size;
			}
		}
	return charge;
}

std::string V3::FlagCrafter::namedColor(const std::string& name, const commonItems::Color& fallback)
{
	if (laFabricaDeColor.getRegisteredColors().contains(name))
		return "\"" + name + "\"";
	return toRgbLiteral(fallback);
}

std::string V3::FlagCrafter::getBaseColor(const CoatOfArms& base, const std::string& colorKey, const std::string& fallback)
{
	// A color that only points at another (color2 = "color1") tells us nothing.
	if (const auto& colorItr = base.colors.find(colorKey); colorItr != base.colors.end() && !colorItr->second.starts_with("color"))
		return colorItr->second;
	return fallback;
}

std::optional<V3::Emblem> V3::FlagCrafter::placeCharge(const std::string& texture,
	 const std::string& color,
	 const std::vector<double>& position,
	 const double scale) const
{
	const auto& known = findKnownTexture("colored_emblems", texture);
	if (!known)
		return std::nullopt;

	Emblem emblem;
	emblem.texture = *known;
	emblem.colors["color1"] = color;
	emblem.colors["color2"] = color;
	emblem.instances.emplace_back(EmblemInstance{position, {scale, scale}, {}, std::nullopt, std::nullopt});
	return emblem;
}

std::optional<std::string> V3::FlagCrafter::craftVariant(const FLAGTYPE flagType, const std::string& baseCoAKey)
{
	const std::map<FLAGTYPE, std::string> suffixes{{Republic, "_crafted_republic"}, {Communist, "_crafted_communist"}, {Fascist, "_crafted_fascist"}};
	if (!suffixes.contains(flagType) || !coatsOfArms.contains(baseCoAKey))
		return std::nullopt;
	const auto variantKey = baseCoAKey + suffixes.at(flagType);
	if (coatsOfArms.contains(variantKey))
		return variantKey;

	// The variant paints with the base coat's own colors. Its charge's colorN mean the base coat's colors too, so we spell them out.
	const auto base = coatsOfArms.at(baseCoAKey);
	const auto white = namedColor("white", commonItems::Color(std::array{255, 255, 255}));
	const auto black = namedColor("black", commonItems::Color(std::array{0, 0, 0}));
	const auto red = namedColor("red", commonItems::Color(std::array{200, 20, 20}));
	const auto yellow = namedColor("yellow", commonItems::Color(std::array{240, 200, 20}));
	const auto color1 = getBaseColor(base, "color1", white);
	const auto color2 = getBaseColor(base, "color2", color1 == white ? black : white);
	const auto color3 = getBaseColor(base, "color3", color1);

	auto [charge, texturedCharge] = getVariantCharge(base, color1, color2);

	CoatOfArms variant;
	variant.pattern = getFallbackPattern();
	if (flagType == Republic)
		craftRepublicVariant(variant, charge, texturedCharge, baseCoAKey, color1, color2, color3);
	else if (flagType == Communist)
		craftCommunistVariant(variant, charge, texturedCharge, red, yellow);
	else if (flagType == Fascist)
		craftFascistVariant(variant, charge, texturedCharge, color1, white, black);

	coatsOfArms[variantKey] = variant;
	return variantKey;
}

std::pair<std::optional<V3::Emblem>, bool> V3::FlagCrafter::getVariantCharge(const CoatOfArms& base, const std::string& color1, const std::string& color2)
{
	std::optional<Emblem> charge;
	auto texturedCharge = false;
	if (const auto& mainCharge = getMainCharge(base); mainCharge)
	{
		charge = mainCharge->first;
		texturedCharge = mainCharge->second;
	}
	if (charge)
	{
		for (auto& color: charge->colors | std::views::values)
			if (color == "color1" || color == "color2" || color == "color3")
				color = getBaseColor(base, color, color == "color1" ? color1 : color2);
		charge->mask.clear();
		charge->instances = {EmblemInstance{{0.5, 0.5}, {0.45, 0.45}, {}, std::nullopt, std::nullopt}};
	}
	return {charge, texturedCharge};
}

void V3::FlagCrafter::craftRepublicVariant(CoatOfArms& variant,
	 const std::optional<Emblem>& charge,
	 const bool texturedCharge,
	 const std::string& baseCoAKey,
	 const std::string& color1,
	 const std::string& color2,
	 const std::string& color3) const
{
	// A tricolor of the coat's colors, its charge in the middle.
	variant.colors["color1"] = color2;
	if (const auto& bands = placeCharge("ce_tricolor_vertical.dds", color1, {0.5, 0.5}, 1.0); bands)
	{
		auto tricolor = *bands;
		tricolor.colors["color2"] = color3;
		tricolor.instances.clear();
		variant.coloredEmblems.emplace_back(tricolor);
	}
	if (charge)
	{
		(texturedCharge ? variant.texturedEmblems : variant.coloredEmblems).emplace_back(*charge);
	}
	else
	{
		// Nothing to tell us apart by but the whole coat, so it goes in the canton.
		CoatOfArms canton;
		canton.parent = baseCoAKey;
		canton.instances.emplace_back(EmblemInstance{{}, {0.5, 0.5}, {0.0, 0.0}, std::nullopt, std::nullopt});
		variant.subs.emplace_back(canton);
	}
}

void V3::FlagCrafter::craftCommunistVariant(CoatOfArms& variant,
	 std::optional<Emblem>& charge,
	 const bool texturedCharge,
	 const std::string& red,
	 const std::string& yellow) const
{
	// Red, with the coat's charge in gold and a star in the canton. No charge, the hammer and sickle.
	variant.colors["color1"] = red;
	if (charge && !texturedCharge)
	{
		for (auto& color: charge->colors | std::views::values)
			color = yellow;
		variant.coloredEmblems.emplace_back(*charge);
		if (const auto& star = placeCharge("ce_star_05.dds", yellow, {0.15, 0.2}, 0.2); star)
			variant.coloredEmblems.emplace_back(*star);
	}
	else if (const auto& hammer = placeCharge("ce_hammer_and_sickle.dds", yellow, {0.5, 0.5}, 0.5); hammer)
	{
		variant.coloredEmblems.emplace_back(*hammer);
	}
}

void V3::FlagCrafter::craftFascistVariant(CoatOfArms& variant,
	 std::optional<Emblem>& charge,
	 const bool texturedCharge,
	 const std::string& color1,
	 const std::string& white,
	 const std::string& black) const
{
	// The coat's first color, a white disc, and the charge in black on it. No charge, a stylized eagle.
	variant.colors["color1"] = color1 == white ? black : color1;
	if (const auto& disc = placeCharge("ce_circle.dds", white, {0.5, 0.5}, 0.55); disc)
		variant.coloredEmblems.emplace_back(*disc);
	if (charge && !texturedCharge)
	{
		for (auto& color: charge->colors | std::views::values)
			color = black;
		charge->instances.front().scale = {0.4, 0.4};
		variant.coloredEmblems.emplace_back(*charge);
	}
	else if (const auto& eagle = placeCharge("ce_eagle_fascist_stylized.dds", black, {0.5, 0.5}, 0.4); eagle)
	{
		variant.coloredEmblems.emplace_back(*eagle);
	}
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
	paintCustomCoA(coa, index);

	const auto coaKey = "converter_" + tag;
	coatsOfArms[coaKey] = coa;
	country->addFlag(Default, coaKey);
}

void V3::FlagCrafter::paintCustomCoA(CoatOfArms& coa, const unsigned int index)
{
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
		coa.pattern = translatePattern(eu5CoA.getPattern(), eu5Key);

	for (const auto& [colorKey, color]: eu5CoA.getColors())
		if (const auto& v3Color = translateColor(color, eu5ColorFactory); v3Color)
			coa.colors.emplace(colorKey, *v3Color);
		else
			Log(LogLevel::Warning) << "EU5 coat of arms " << eu5Key << " has " << colorKey << " " << color << " that's no color we know. Leaving it to Vic3.";

	for (const auto& eu5Emblem: eu5CoA.getTexturedEmblems())
		translateEmblem(eu5Emblem, "textured_emblems", eu5Key, eu5ColorFactory, coa);
	for (const auto& eu5Emblem: eu5CoA.getColoredEmblems())
		translateEmblem(eu5Emblem, "colored_emblems", eu5Key, eu5ColorFactory, coa);

	translateSubs(eu5CoA, eu5Key, coatOfArmsLoader, eu5ColorFactory, coa);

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

std::string V3::FlagCrafter::translatePattern(const std::string& eu5Pattern, const std::string& eu5Key)
{
	if (const auto& pattern = translateTexture("patterns", eu5Pattern); pattern)
		return *pattern;

	Log(LogLevel::Debug) << "EU5 coat of arms " << eu5Key << " has pattern " << eu5Pattern
								<< " that neither Vic3 nor the EU5 installation has, nor a Vic3 one by name. Using " << getFallbackPattern() << ".";
	return getFallbackPattern();
}

void V3::FlagCrafter::translateSubs(const EU5::CoatOfArms& eu5CoA,
	 const std::string& eu5Key,
	 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
	 const commonItems::Color::Factory& eu5ColorFactory,
	 CoatOfArms& coa)
{
	for (const auto& eu5Sub: eu5CoA.getSubs())
	{
		auto sub = translateCoA(*eu5Sub, eu5Key, coatOfArmsLoader, eu5ColorFactory);
		if (sub.parent.empty() && sub.pattern.empty() && sub.texturedEmblems.empty() && sub.coloredEmblems.empty() && sub.subs.empty())
			continue; // Nothing left to draw.
		coa.subs.emplace_back(sub);
	}
}

void V3::FlagCrafter::translateEmblem(const EU5::Emblem& eu5Emblem,
	 const std::string& folder,
	 const std::string& eu5Key,
	 const commonItems::Color::Factory& eu5ColorFactory,
	 CoatOfArms& coa)
{
	// Emblems nobody has a stand-in for (a removed mod's, usually) become a plain Vic3 charge in the same spot - a textured one too, as a colored
	// charge in color2 so it stands out from the field. Only if Vic3 has no plain charge either does the emblem go. A coat with a hole is
	// better than a coat with an error.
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
		Log(LogLevel::Debug) << "EU5 coat of arms " << eu5Key << " has emblem " << eu5Emblem.getTexture()
									<< " that neither Vic3 nor the EU5 installation has, nor a Vic3 one by name. Drawing " << *fallbackEmblem << " instead.";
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
		Log(LogLevel::Debug) << "EU5 coat of arms " << eu5Key << " has emblem " << eu5Emblem.getTexture()
									<< " that neither Vic3 nor the EU5 installation has, and Vic3 has no plain emblem to draw instead. Dropping it.";
		return;
	}
	emblem.mask = eu5Emblem.getMask();
	for (const auto& instance: eu5Emblem.getInstances())
		emblem.instances.emplace_back(translateInstance(instance));
	target->emplace_back(emblem);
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

	// Vic3 has it, or EU5 does and we bring it along, or a stand-in, or nothing.
	auto& resolved = resolvedTextures[folder][texture];

	// Vic3 has it, or has the same texture in another format (EU5's pattern_solid.dds is Vic3's pattern_solid.tga).
	if (const auto& known = findKnownTexture(folder, texture); known)
	{
		if (*known != texture)
			++renamedTextures;
		resolved = known;
		return resolved;
	}

	// EU5's own, straight from the installation.
	if (const auto& folderItr = eu5Textures.find(folder); folderItr != eu5Textures.end())
		if (const auto& textureItr = folderItr->second.find(texture); textureItr != folderItr->second.end())
		{
			++copiedTextures;
			eu5TexturesToCopy[folder].emplace(texture, textureItr->second);
			resolved = texture;
			return resolved;
		}

	// A Vic3 one by the same word: ce_mymod_lion_passant.dds draws ce_lion.dds.
	if (const auto& named = findTextureByName(folder, texture); named)
	{
		++namedTextures;
		Log(LogLevel::Debug) << "EU5 " << folder << " " << texture << " is in neither Vic3 nor EU5. Drawing " << named->first << ", which shares \""
									<< named->second << "\".";
		resolved = named->first;
		return resolved;
	}

	++fallbackTextures;
	return std::nullopt;
}

std::optional<std::pair<std::string, std::string>> V3::FlagCrafter::findTextureByName(const std::string& folder, const std::string& texture) const
{
	// The longest word of the name decides, and of the Vic3 textures that have it, the shortest name is the plainest (ce_lion before
	// ce_lion_rampant). Returns the texture and the word.
	const auto& knownItr = knownTextures.find(folder);
	if (knownItr == knownTextures.end())
		return std::nullopt;
	auto words = getNameWords(texture);
	std::ranges::stable_sort(words, [](const std::string& lhs, const std::string& rhs) {
		return lhs.size() > rhs.size();
	});
	for (const auto& word: words)
	{
		std::optional<std::string> best;
		for (const auto& known: knownItr->second)
		{
			if (best && known.size() >= best->size())
				continue;
			if (const auto& knownWords = getNameWords(known); std::ranges::find(knownWords, word) != knownWords.end())
				best = known;
		}
		if (best)
			return std::make_pair(*best, word);
	}
	return std::nullopt;
}

std::vector<std::string> V3::FlagCrafter::getNameWords(const std::string& texture)
{
	// ce_eu5_lion_passant_02.dds -> eu5, lion, passant. The kind prefix, numbers and two-letter bits say nothing about the picture.
	std::vector<std::string> words;
	for (const auto& part: std::filesystem::path(texture).stem().string() | std::views::split('_'))
	{
		std::string word(part.begin(), part.end());
		if (word.size() < 3 || word == "pattern" || std::ranges::all_of(word, [](const unsigned char c) {
				 return std::isdigit(c);
			 }))
			continue;
		words.emplace_back(word);
	}
	return words;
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
