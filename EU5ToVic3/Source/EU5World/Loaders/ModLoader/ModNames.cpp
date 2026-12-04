#include "ModNames.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "StringUtils.h"
#include <istream>

namespace
{
std::string trim(const std::string& text)
{
	const auto first = text.find_first_not_of(" \t\r\n");
	if (first == std::string::npos)
		return {};
	const auto last = text.find_last_not_of(" \t\r\n");
	return text.substr(first, last - first + 1);
}
} // namespace

EU5::ModNames::ModNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::ModNames::registerKeys()
{
	registerKeyword("latest_mods_used", [this](std::istream& theStream) {
		parseUsedMods(commonItems::stringOfItem(theStream).getString());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU5::ModNames::parseUsedMods(const std::string& block)
{
	// block is "= { name="version" name="version" }" or "{ ... }".
	const auto opening = block.find('{');
	const auto closing = block.rfind('}');
	if (opening == std::string::npos || closing == std::string::npos || closing < opening)
		return;
	const auto contents = block.substr(opening + 1, closing - opening - 1);

	size_t position = 0;
	while (position < contents.size())
	{
		const auto equals = contents.find('=', position);
		if (equals == std::string::npos)
			break;
		const auto name = commonItems::remQuotes(trim(contents.substr(position, equals - position)));

		// The version is a single token, quoted or not.
		auto valueStart = contents.find_first_not_of(" \t\r\n", equals + 1);
		if (valueStart == std::string::npos)
			valueStart = contents.size();
		size_t valueEnd;
		if (valueStart < contents.size() && contents[valueStart] == '"')
		{
			valueEnd = contents.find('"', valueStart + 1);
			valueEnd = valueEnd == std::string::npos ? contents.size() : valueEnd + 1;
		}
		else
		{
			valueEnd = contents.find_first_of(" \t\r\n", valueStart);
			if (valueEnd == std::string::npos)
				valueEnd = contents.size();
		}
		const auto version = commonItems::remQuotes(contents.substr(valueStart, valueEnd - valueStart));

		if (!name.empty())
			usedMods.emplace_back(name, version);
		position = valueEnd;
	}
}
