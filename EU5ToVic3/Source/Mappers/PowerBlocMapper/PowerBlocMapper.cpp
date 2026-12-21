#include "PowerBlocMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::PowerBlocMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Loading power bloc rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	linkParser.clearRegisteredKeywords();
	hreParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << governmentIdentities.size() << " governments lead " << identities.size() << " identities.";
}

void mappers::PowerBlocMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	linkParser.clearRegisteredKeywords();
	hreParser.clearRegisteredKeywords();
}

void mappers::PowerBlocMapper::registerKeys()
{
	registerKeyword("great_powers_only", [this](std::istream& theStream) {
		greatPowersOnly = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("link", [this](std::istream& theStream) {
		linkGovernments.clear();
		linkIdentity.clear();
		linkParser.parseStream(theStream);
		for (const auto& government: linkGovernments)
			governmentIdentities.emplace(government, linkIdentity); // First one wins.
	});
	registerKeyword("fallback_name", [this](std::istream& theStream) {
		fallbackName = commonItems::getString(theStream);
	});
	registerKeyword("hre", [this](std::istream& theStream) {
		hreParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& identity, std::istream& theStream) {
		identities.insert_or_assign(identity, PowerBlocIdentity(theStream));
	});

	linkParser.registerKeyword("eu5", [this](std::istream& theStream) {
		linkGovernments.emplace_back(commonItems::getString(theStream));
	});
	linkParser.registerKeyword("vic3", [this](std::istream& theStream) {
		linkIdentity = commonItems::getString(theStream);
	});
	linkParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	hreParser.registerKeyword("identity", [this](std::istream& theStream) {
		hreIdentity = commonItems::getString(theStream);
	});
	hreParser.registerKeyword("dlc_principle", [this](std::istream& theStream) {
		hreDLCPrinciple = commonItems::getString(theStream);
	});
	hreParser.registerKeyword("decentralized_identity", [this](std::istream& theStream) {
		hreDecentralizedIdentity = commonItems::getString(theStream);
	});
	hreParser.registerKeyword("decentralized_dlc_principle", [this](std::istream& theStream) {
		hreDecentralizedDLCPrinciple = commonItems::getString(theStream);
	});
	hreParser.registerKeyword("color", [this](std::istream& theStream) {
		hreColor = commonItems::Color::Factory().getColor(theStream);
	});
	hreParser.registerKeyword("founded", [this](std::istream& theStream) {
		hreFounded = date(commonItems::getString(theStream));
	});
	hreParser.registerKeyword("name", [this](std::istream& theStream) {
		hreName = commonItems::getString(theStream);
	});
	hreParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::PowerBlocMapper::getIdentity(const std::string& government) const
{
	if (const auto& identityItr = governmentIdentities.find(government); identityItr != governmentIdentities.end())
		return identityItr->second;
	return std::nullopt;
}

std::optional<std::string> mappers::PowerBlocMapper::getDLCPrinciple(const std::string& identity) const
{
	if (const auto& identityItr = identities.find(identity); identityItr != identities.end() && !identityItr->second.getDLCPrinciple().empty())
		return identityItr->second.getDLCPrinciple();
	return std::nullopt;
}

std::string mappers::PowerBlocMapper::getName(const std::string& identity, const int pick) const
{
	if (const auto& identityItr = identities.find(identity); identityItr != identities.end() && !identityItr->second.getNames().empty())
	{
		const auto& names = identityItr->second.getNames();
		return names[static_cast<size_t>(pick) % names.size()];
	}
	return fallbackName;
}
