#include "outLocalizations.h"
#include "ModFile.h"
#include "Vic3Languages.h"
#include <algorithm>

namespace
{
std::string sanitize(std::string text)
{
	// An unescaped quote ends the entry early and takes the rest of the file down with it.
	std::ranges::replace(text, '"', '\'');
	return text;
}

std::ofstream openLocFile(const std::filesystem::path& outputName, const std::string& language, const std::string& fileName)
{
	auto output = helpers::createScriptFile(outputName, std::filesystem::path("localization") / language / "replace" / (fileName + "_l_" + language + ".yml"));
	output << "l_" << language << ":\n";
	return output;
}

void exportLocFiles(const std::filesystem::path& outputName, const std::string& fileName, const V3::LocalizationManager::Locs& locs)
{
	for (const auto& [language, texts]: locs)
	{
		auto output = openLocFile(outputName, language, fileName);
		OUT::outLocs(output, texts);
		output.close();
	}
}
} // namespace

void OUT::outLocs(std::ostream& output, const std::map<std::string, std::string>& locs)
{
	for (const auto& [key, text]: locs)
		output << " " << key << ": \"" << sanitize(text) << "\"\n";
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

void OUT::exportLocs(const std::filesystem::path& outputName, const V3::LocalizationManager& localizationManager)
{
	exportLocFiles(outputName, "converted_countries", localizationManager.getCountryLocs());
	exportLocFiles(outputName, "99_converted_religions", localizationManager.getReligionLocs());
	exportLocFiles(outputName, "99_converted_cultures", localizationManager.getCultureLocs());
	exportLocFiles(outputName, "names/99_converted_culture_names", localizationManager.getCultureNameLocs());
	exportLocFiles(outputName, "99_converted_characters", localizationManager.getCharacterLocs());
}

void OUT::exportPowerBlocLocs(const std::filesystem::path& outputName, const std::vector<V3::PowerBloc>& powerBlocs)
{
	for (const auto& language: helpers::vic3Languages)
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
	for (const auto& language: helpers::vic3Languages)
	{
		auto output = openLocFile(outputName, language, "converted_colonial_renames");
		outColonialRenameLocs(output, colonialRenames);
		output.close();
	}
}
