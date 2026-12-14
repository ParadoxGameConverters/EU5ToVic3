#include "WarParticipant.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <sstream>

EU5::WarParticipant::WarParticipant(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	historyParser.clearRegisteredKeywords();
	requestParser.clearRegisteredKeywords();
}

void EU5::WarParticipant::registerKeys()
{
	registerKeyword("country", [this](std::istream& theStream) {
		countryID = commonItems::getInt(theStream);
	});
	registerKeyword("status", [this](std::istream& theStream) {
		status = commonItems::getString(theStream);
	});
	registerKeyword("all_history", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			historyParser.parseStream(blobStream);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	historyParser.registerKeyword("request", [this](std::istream& theStream) {
		requestParser.parseStream(theStream);
	});
	historyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	requestParser.registerKeyword("side", [this](std::istream& theStream) {
		const auto theSide = commonItems::getString(theStream);
		if (side.empty())
			side = theSide; // First request is the one that brought them in.
	});
	requestParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
