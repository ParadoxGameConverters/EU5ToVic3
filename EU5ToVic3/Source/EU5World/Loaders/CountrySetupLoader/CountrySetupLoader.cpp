#include "CountrySetupLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <fstream>
#include <sstream>

void EU5::CountrySetupLoader::loadCountrySetups(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);

	for (const auto& file: modFS.GetAllFilesInFolder("in_game/setup/countries"))
	{
		if (file.extension() != ".txt") // There's a 00_readme.info in there with a TAG = { } template. We don't want a TAG tag.
			continue;
		parseFile(file);
	}

	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << countrySetups.size() << " country setups loaded.";
}

void EU5::CountrySetupLoader::loadCountrySetups(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CountrySetupLoader::loadFormables(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/formable_countries"))
	{
		if (file.extension() != ".txt") // There's a readme.txt in there too, but it holds only comments.
			continue;
		std::ifstream theStream(file);
		loadFormables(theStream, colorFactory);
	}
	Log(LogLevel::Info) << "<> " << formables.size() << " formables loaded.";
}

void EU5::CountrySetupLoader::loadFormables(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerFormableKeys(colorFactory);
	commonItems::absorbBOM(theStream);
	formablesParser.parseStream(theStream);
	formablesParser.clearRegisteredKeywords();
}

void EU5::CountrySetupLoader::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& tag, std::istream& theStream) {
		const CountrySetup newSetup(theStream, colorFactory, "Country " + tag);
		if (newSetup.foundScalar())
		{
			Log(LogLevel::Warning) << "Country setup for " << tag << " is not a block (" << *newSetup.getScalar() << "). Ignoring.";
			return;
		}
		if (!newSetup.getColor())
			Log(LogLevel::Warning) << "Country setup for " << tag << " has no usable color. Vic3 side will paint it as it sees fit.";
		countrySetups[tag] = newSetup; // Mods override.
	});
}

void EU5::CountrySetupLoader::registerFormableKeys(const commonItems::Color::Factory& colorFactory)
{
	formablesParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& formableKey, std::istream& theStream) {
		// A formable is filed under the tag it forms, not under its own key: in 00_formable_countries.txt
		//		GBR_f = { ... tag = GBR color = map_GBR ... }
		// goes in as GBR. So one without a tag is of no use. Neither is an entry that is a lone value (x = none) instead of a block.
		const CountrySetup formable(theStream, colorFactory, "Formable " + formableKey);
		if (formable.foundScalar() || formable.getTag().empty())
			return;
		formables[formable.getTag()] = formable; // Mods override.
	});
}

std::optional<commonItems::Color> EU5::CountrySetupLoader::getColor(const std::string& tag) const
{
	if (const auto& setupItr = countrySetups.find(tag); setupItr != countrySetups.end())
		return setupItr->second.getColor();
	if (const auto& formableItr = formables.find(tag); formableItr != formables.end())
		return formableItr->second.getColor();
	return std::nullopt;
}

std::optional<std::string> EU5::CountrySetupLoader::getCulture(const std::string& tag) const
{
	if (const auto& setupItr = countrySetups.find(tag); setupItr != countrySetups.end() && !setupItr->second.getCulture().empty())
		return setupItr->second.getCulture();
	return std::nullopt;
}

std::optional<std::string> EU5::CountrySetupLoader::getReligion(const std::string& tag) const
{
	if (const auto& setupItr = countrySetups.find(tag); setupItr != countrySetups.end() && !setupItr->second.getReligion().empty())
		return setupItr->second.getReligion();
	return std::nullopt;
}
