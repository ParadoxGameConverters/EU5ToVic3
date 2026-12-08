#include "outLocalizations.h"
#include "CommonFunctions.h"
#include "CountryManager/EU5Country.h"
#include <fstream>
#include <optional>
#include <ranges>

namespace
{
std::string sanitize(std::string text)
{
	// An unescaped quote ends the entry early and takes the rest of the file down with it.
	std::ranges::replace(text, '"', '\'');
	return text;
}

bool isKnown(const V3::LocalizationLoader& knownLocs, const std::string& key, const std::string& language)
{
	// Known in *this* language. Decentralized World names its nations everywhere, but has adjectives in english only.
	const auto& locMap = knownLocs.getLocMapForKey(key);
	return locMap && locMap->contains(language);
}

std::optional<std::string> pickLoc(const std::map<std::string, std::string>& locBlock,
	 const V3::LocalizationLoader& knownLocs,
	 const std::string& key,
	 const std::string& language)
{
	// Our own loc in this language, our own in english, or what the game already says in english (Decentralized World's cultures).
	if (locBlock.contains(language))
		return locBlock.at(language);
	if (locBlock.contains("english"))
		return locBlock.at("english");
	return knownLocs.getLocForKey(key, language);
}

std::ofstream openLocFile(const std::filesystem::path& outputName, const std::string& language, const std::string& fileName)
{
	const auto folder = "output" / outputName / "localization" / language / "replace";
	std::filesystem::create_directories(folder);
	std::ofstream output(folder / (fileName + "_l_" + language + ".yml"));
	if (!output.is_open())
		throw std::runtime_error("Could not create " + (folder / (fileName + "_l_" + language + ".yml")).string());
	output << commonItems::utf8BOM << "l_" << language << ":\n";
	return output;
}
} // namespace

void OUT::outCountryLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& country: countries | std::views::values)
	{
		const auto& tag = country->getTag();
		// A vanilla tag goes by its vanilla name, even when an EU5 country took it over. Only tags Vic3 has no names for get ours,
		// and so do countries that went by a name of their own in EU5 (the Yuan ruling China stay the Yuan).
		const auto ownName = country->getSourceCountry() && country->getSourceCountry()->hasCustomName();
		if (ownName || !isKnown(knownLocs, tag, language))
			output << " " << tag << ": \"" << sanitize(country->getName(language)) << "\"\n";
		if (ownName || !isKnown(knownLocs, tag + "_ADJ", language))
			output << " " << tag << "_ADJ: \"" << sanitize(country->getAdjective(language)) << "\"\n";
		// Always overwrite flavor to avoid anachronistic loc.
		output << " " << tag << "_FLAVOR_TEXT: \"$GENERIC_FLAVOR_TEXT$\"\n";
	}
}

void OUT::outReligionLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& religion: religions | std::views::values)
	{
		if (isKnown(knownLocs, religion.name, language))
			continue;
		if (const auto& loc = pickLoc(religion.locBlock, knownLocs, religion.name, language); loc)
			output << " " << religion.name << ": \"" << sanitize(*loc) << "\"\n";
		else if (!religion.skipExport)
			output << " " << religion.name << ": \"" << religion.name << "\"\n"; // Better an ugly name than a missing one.
	}
}

void OUT::outCultureLocs(std::ostream& output,
	 const std::string& language,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& culture: cultures | std::views::values)
	{
		if (isKnown(knownLocs, culture.name, language))
			continue;
		if (const auto& loc = pickLoc(culture.locBlock, knownLocs, culture.name, language); loc)
			output << " " << culture.name << ": \"" << sanitize(*loc) << "\"\n";
		else if (!culture.skipExport)
			output << " " << culture.name << ": \"" << culture.name << "\"\n"; // Better an ugly name than a missing one.
	}
}

void OUT::outPowerBlocLocs(std::ostream& output, const std::string& language, const std::vector<V3::PowerBloc>& powerBlocs)
{
	for (const auto& bloc: powerBlocs)
		if (bloc.localizations.contains(language))
			output << " " << bloc.name << ": \"" << sanitize(bloc.localizations.at(language)) << "\"\n";
}

void OUT::outColonialRenameLocs(std::ostream& output, const std::map<std::string, std::string>& colonialRenames)
{
	// English everywhere. The country names come from the game itself, in whatever language it speaks.
	for (const auto& [tag, colonialTag]: colonialRenames)
	{
		const auto key = "converted_" + tag + "_becomes_" + colonialTag + "_decision";
		output << " " << key << ": \"Become $" << colonialTag << "$\"\n";
		output << " " << key << "_desc: \"We kept the name our founders gave us while we answered to an overlord. Now that we are free, we may "
				 << "take up the name the world knows our land by.\"\n";
	}
}

void OUT::exportCountryNamesAdjectivesAndFlavor(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<V3::Country>>& countries,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& language: knownVic3Localizations)
	{
		auto output = openLocFile(outputName, language, "converted_countries");
		outCountryLocs(output, language, countries, knownLocs);
		output.close();
	}
}

void OUT::exportReligionLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, mappers::ReligionDef>& religions,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& language: knownVic3Localizations)
	{
		auto output = openLocFile(outputName, language, "99_converted_religions");
		outReligionLocs(output, language, religions, knownLocs);
		output.close();
	}
}

void OUT::exportPowerBlocLocs(const std::filesystem::path& outputName, const std::vector<V3::PowerBloc>& powerBlocs)
{
	for (const auto& language: knownVic3Localizations)
	{
		auto output = openLocFile(outputName, language, "converted_power_blocs");
		outPowerBlocLocs(output, language, powerBlocs);
		output.close();
	}
}

void OUT::exportColonialRenameLocs(const std::filesystem::path& outputName, const std::map<std::string, std::string>& colonialRenames)
{
	if (colonialRenames.empty())
		return;
	for (const auto& language: knownVic3Localizations)
	{
		auto output = openLocFile(outputName, language, "converted_colonial_renames");
		outColonialRenameLocs(output, colonialRenames);
		output.close();
	}
}

void OUT::exportCultureLocs(const std::filesystem::path& outputName,
	 const std::map<std::string, mappers::CultureDef>& cultures,
	 const V3::LocalizationLoader& knownLocs)
{
	for (const auto& language: knownVic3Localizations)
	{
		auto output = openLocFile(outputName, language, "99_converted_cultures");
		outCultureLocs(output, language, cultures, knownLocs);
		output.close();

		// Generated cultures carry name lists EU5 names for. Those are english only, since we read them off disk.
		const auto namesFolder = "output" / outputName / "localization" / language / "replace/names";
		std::filesystem::create_directories(namesFolder);
		std::ofstream names(namesFolder / ("dw_converted_culture_names_l_" + language + ".yml"));
		if (!names.is_open())
			throw std::runtime_error("Could not create " + (namesFolder / ("dw_converted_culture_names_l_" + language + ".yml")).string());
		names << commonItems::utf8BOM << "l_" << language << ":\n";
		std::set<std::string> seenNames;
		for (const auto& culture: cultures | std::views::values)
			for (const auto& [name, locName]: culture.nameLocBlock)
				if (!seenNames.contains(name) && !knownLocs.getLocMapForKey(name))
				{
					names << " " << name << ": \"" << sanitize(locName) << "\"\n";
					seenNames.emplace(name);
				}
		names.close();
	}
}
