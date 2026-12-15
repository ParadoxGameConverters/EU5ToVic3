#include "AdvanceEntry.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <charconv>

int EU5::AdvanceEntry::parseAge(const std::string& ageName)
{
	// age_1_traditions, age_2_renaissance... Mods may add their own, so we read the number up to the next _ rather than the name.
	if (ageName.starts_with("age_"))
	{
		const auto numberEnd = std::min(ageName.find('_', 4), ageName.size());
		int age = 0;
		if (const auto [end, error] = std::from_chars(ageName.data() + 4, ageName.data() + numberEnd, age);
			 error == std::errc() && end == ageName.data() + numberEnd && age >= 1)
			return age;
	}
	Log(LogLevel::Warning) << "Advance age " << ageName << " is not age_<number>_<name>. Counting it as age 1.";
	return 1; // as old as can be
}

EU5::AdvanceEntry::AdvanceEntry(std::istream& theStream, const mappers::AdvanceCategoryMapper& categoryMapper)
{
	registerKeys(categoryMapper);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::AdvanceEntry::registerKeys(const mappers::AdvanceCategoryMapper& categoryMapper)
{
	registerKeyword("age", [this](std::istream& theStream) {
		age = parseAge(commonItems::getString(theStream));
	});
	registerKeyword("for", [this](std::istream& theStream) {
		declaredCategory = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, [this, &categoryMapper](const std::string& key, std::istream& theStream) {
		commonItems::ignoreItem(key, theStream);
		// legitimacy, republican tradition and devotion are one bonus for three governments: one vote, not three.
		if (const auto& alternatives = categoryMapper.getAlternatives(key); alternatives && !votedAlternatives.emplace(*alternatives).second)
			return;
		if (const auto& category = categoryMapper.getCategory(key); category)
			++votes[*category];
		else if (!categoryMapper.isKnown(key))
			unknownKeys.emplace(key);
	});
}

std::string EU5::AdvanceEntry::getCategory() const
{
	if (declaredCategory == "adm" || declaredCategory == "dip" || declaredCategory == "mil")
		return declaredCategory;
	if (votes.empty())
		return "adm"; // An advance that does nothing we know of is society.

	// Most votes win. In a draw, war comes before money, and money before society.
	const auto mil = getVotes("mil");
	const auto dip = getVotes("dip");
	const auto adm = getVotes("adm");
	if (mil >= dip && mil >= adm)
		return "mil";
	if (dip >= adm)
		return "dip";
	return "adm";
}

int EU5::AdvanceEntry::getVotes(const std::string& category) const
{
	if (const auto& votesItr = votes.find(category); votesItr != votes.end())
		return votesItr->second;
	return 0;
}
