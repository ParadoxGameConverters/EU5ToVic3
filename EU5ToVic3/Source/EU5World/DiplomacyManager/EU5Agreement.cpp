#include "EU5Agreement.h"
#include "CommonRegexes.h"
#include "NamedTarget.h"
#include "ParserHelpers.h"

EU5::Agreement::Agreement(std::istream& theStream, std::string theAgreementClass): agreementClass(std::move(theAgreementClass))
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	if (agreementType.empty())
		agreementType = agreementClass;
}

void EU5::Agreement::registerKeys()
{
	registerKeyword("first", [this](std::istream& theStream) {
		firstID = commonItems::getInt(theStream);
	});
	registerKeyword("second", [this](std::istream& theStream) {
		secondID = commonItems::getInt(theStream);
	});
	registerKeyword("start_date", [this](std::istream& theStream) {
		startDate = date(commonItems::getString(theStream));
	});
	registerKeyword("named_targets", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			auto blobStream = std::stringstream(blob);
			parseNamedTarget(blobStream);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::Agreement::parseNamedTarget(std::istream& theStream)
{
	// { flag=subject_type target={ type=subject_type object=vassal } } - we're after the object, if the flag says it's a type.
	const NamedTarget namedTarget(theStream);
	const auto& flag = namedTarget.getFlag();
	if ((flag == "subject_type" || flag == "scripted_relation_type") && !namedTarget.getObject().empty())
		agreementType = namedTarget.getObject();
}
