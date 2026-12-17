#include "EU5Pop.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <charconv>

namespace
{
// Reads a save field that should hold a numeric ID (culture, religion) and says whether it really does.
// The whole string must be a number: "12" gives 12, while "", "abc" and "12abc" give nullopt. Unlike std::stoi it never
// throws and never accepts a number with junk after it.
// A garbled value thus becomes "none" (no culture, no religion) rather than some wrong culture or religion.
std::optional<int> parseID(const std::string& theString)
{
	int theID = 0;
	const auto* const end = theString.data() + theString.size();
	if (const auto [ptr, ec] = std::from_chars(theString.data(), end, theID); ec == std::errc() && ptr == end)
		return theID;
	return std::nullopt;
}
} // namespace

EU5::Pop::Pop(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

EU5::Pop::Pop(std::string theType, std::string theCulture, std::string theReligion, const double theSize):
	 type(std::move(theType)),
	 culture(std::move(theCulture)),
	 religion(std::move(theReligion)),
	 size(theSize)
{
}

void EU5::Pop::registerKeys()
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("estate", [this](std::istream& theStream) {
		estate = commonItems::getString(theStream);
	});
	registerKeyword("status", [this](std::istream& theStream) {
		status = commonItems::getString(theStream);
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		cultureID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religionID = parseID(commonItems::getString(theStream));
	});
	registerKeyword("size", [this](std::istream& theStream) {
		size = commonItems::getDouble(theStream);
	});
	registerKeyword("literacy", [this](std::istream& theStream) {
		literacy = commonItems::getDouble(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
