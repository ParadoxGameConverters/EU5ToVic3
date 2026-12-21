#include "TreatyArticleDefinition.h"
#include "CommonRegexes.h"
#include "DLCFeatureScanner.h"
#include "ParserHelpers.h"

V3::TreatyArticleDefinition::TreatyArticleDefinition(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::TreatyArticleDefinition::registerKeys()
{
	registerKeyword("kind", [this](std::istream& theStream) {
		mutual = commonItems::getString(theStream) == "mutual";
	});
	registerKeyword("mutual_exclusions", [this](std::istream& theStream) {
		for (const auto& article: commonItems::getStrings(theStream))
			mutualExclusions.emplace(article);
	});
	registerKeyword("has_dlc_feature", [this](std::istream& theStream) {
		dlcFeatures.emplace(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		const auto item = commonItems::stringOfItem(theStream).getString();
		if (item.find('{') == std::string::npos)
			return;
		std::stringstream itemStream(item);
		const auto features = DLCFeatureScanner(itemStream).getFeatures();
		dlcFeatures.insert(features.begin(), features.end());
	});
}
