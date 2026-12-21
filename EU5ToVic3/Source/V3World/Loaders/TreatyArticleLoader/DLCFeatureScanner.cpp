#include "DLCFeatureScanner.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

V3::DLCFeatureScanner::DLCFeatureScanner(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void V3::DLCFeatureScanner::registerKeys()
{
	registerKeyword("has_dlc_feature", [this](std::istream& theStream) {
		features.emplace(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		const auto item = commonItems::stringOfItem(theStream).getString();
		if (item.find('{') == std::string::npos)
			return;
		std::stringstream itemStream(item);
		const auto nestedFeatures = DLCFeatureScanner(itemStream).getFeatures();
		features.insert(nestedFeatures.begin(), nestedFeatures.end());
	});
}
