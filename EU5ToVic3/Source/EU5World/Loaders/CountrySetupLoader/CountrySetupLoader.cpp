#include "CountrySetupLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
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

void EU5::CountrySetupLoader::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& tag, std::istream& theStream) {
		const auto setupBlob = commonItems::stringOfItem(theStream).getString();
		if (setupBlob.find('{') == std::string::npos)
		{
			Log(LogLevel::Warning) << "Country setup for " << tag << " is not a block (" << setupBlob << "). Ignoring.";
			return;
		}
		std::stringstream setupStream(setupBlob);
		const CountrySetup newSetup(setupStream, colorFactory);
		if (!newSetup.getColor())
			Log(LogLevel::Warning) << "Country setup for " << tag << " has no usable color. Vic3 side will paint it as it sees fit.";
		countrySetups[tag] = newSetup; // Mods override.
	});
}

std::optional<commonItems::Color> EU5::CountrySetupLoader::getColor(const std::string& tag) const
{
	if (const auto& setupItr = countrySetups.find(tag); setupItr != countrySetups.end())
		return setupItr->second.getColor();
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
