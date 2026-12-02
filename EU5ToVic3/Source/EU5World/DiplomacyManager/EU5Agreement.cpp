#include "EU5Agreement.h"
#include "CommonRegexes.h"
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
	std::string flag;
	std::string object;

	parser targetParser;
	targetParser.registerKeyword("object", [&object](std::istream& theStream) {
		object = commonItems::getString(theStream);
	});
	targetParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	parser namedTargetParser;
	namedTargetParser.registerKeyword("flag", [&flag](std::istream& theStream) {
		flag = commonItems::getString(theStream);
	});
	namedTargetParser.registerKeyword("target", [&targetParser](std::istream& theStream) {
		targetParser.parseStream(theStream);
	});
	namedTargetParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	namedTargetParser.parseStream(theStream);

	if ((flag == "subject_type" || flag == "scripted_relation_type") && !object.empty())
		agreementType = object;
}
