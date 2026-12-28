#include "CountryName.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::CountryName::CountryName(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	keyParser.clearRegisteredKeywords();
	basesParser.clearRegisteredKeywords();

	// country_name=SWE is no block for our keys to read. The parser hands us such a lone value as its scalar, and that is the name.
	if (foundScalar())
		name = *getScalar();
}

void EU5::CountryName::registerKeys()
{
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	// Overrides are loc keys, unless we're named after our dynasty. Then they're entire localization structures:
	// override_name={ key="game_dynasty_name_struct_notooltip" variables={ { key="NAME" value={ key="Kō" text=no } } ... } }.
	// We don't assemble those, so such countries go by their own name.
	registerKeyword("override_name", [this](std::istream& theStream) {
		const commonItems::stringOfItem overrideItem(theStream);
		if (overrideItem.foundScalar())
			overrideName = *overrideItem.getScalar();
	});
	registerKeyword("override_adj", [this](std::istream& theStream) {
		const commonItems::stringOfItem overrideItem(theStream);
		if (overrideItem.foundScalar())
			overrideAdjective = *overrideItem.getScalar();
	});
	registerKeyword("key", [this](std::istream& theStream) {
		keyParser.parseStream(theStream);
	});
	registerKeyword("bases", [this](std::istream& theStream) {
		basesParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	keyParser.registerKeyword("Adjective", [this](std::istream& theStream) {
		adjective = commonItems::getString(theStream);
	});
	keyParser.registerKeyword("Custom_Name", [this](std::istream& theStream) {
		playerGivenName = commonItems::getString(theStream);
	});
	keyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	basesParser.registerKeyword("Base", [this](std::istream& theStream) {
		// A base that goes by a block of its own is a country name like any other. If it too has a base, that's whose adjective we want.
		const CountryName baseName(theStream);
		base = baseName.getBase().empty() ? baseName.getNameKey() : baseName.getBase();
	});
	basesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
