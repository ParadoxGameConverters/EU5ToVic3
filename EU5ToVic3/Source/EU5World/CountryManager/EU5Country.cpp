#include "EU5Country.h"

EU5::Country::Country(std::string theTag, const int theID): tag(std::move(theTag)), countryID(theID)
{
}

std::string EU5::Country::getName(const std::string& language) const
{
	if (namesByLanguage.contains(language))
		return namesByLanguage.at(language);

	// if we're lacking a specific language, try with english.
	if (namesByLanguage.contains("english"))
		return namesByLanguage.at("english");

	// otherwise, eh.
	return std::string();
}
