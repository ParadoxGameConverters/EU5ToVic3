#include "PoliticalDefinesLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void V3::PoliticalDefinesLoader::loadPoliticalDefines(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading political defines.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
}

void V3::PoliticalDefinesLoader::loadPoliticalDefines(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::PoliticalDefinesLoader::registerKeys()
{
	registerKeyword("leading_pack_share", [this](std::istream& theStream) {
		leadingPackShare = commonItems::getDouble(theStream);
	});
	registerKeyword("literate_country", [this](std::istream& theStream) {
		literateCountry = commonItems::getDouble(theStream);
	});
	registerKeyword("schools_institution", [this](std::istream& theStream) {
		schoolsInstitution = commonItems::getString(theStream);
	});
	registerKeyword("treaty_binding_years", [this](std::istream& theStream) {
		treatyBindingYears = commonItems::getInt(theStream);
	});
	registerKeyword("default_liberty_desire", [this](std::istream& theStream) {
		defaultLibertyDesire = commonItems::getDouble(theStream);
	});
	registerKeyword("releasable_state_share", [this](std::istream& theStream) {
		releasableStateShare = commonItems::getDouble(theStream);
	});
	registerKeyword("old_world_region", [this](std::istream& theStream) {
		oldWorldRegion = commonItems::getString(theStream);
	});
	registerKeyword("franchise_laws", [this](std::istream& theStream) {
		const auto& laws = commonItems::getStrings(theStream);
		franchiseLaws = {laws.begin(), laws.end()};
	});
	registerKeyword("electing_parliament_cultures", [this](std::istream& theStream) {
		const auto& cultures = commonItems::getStrings(theStream);
		electingParliamentCultures = {cultures.begin(), cultures.end()};
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
