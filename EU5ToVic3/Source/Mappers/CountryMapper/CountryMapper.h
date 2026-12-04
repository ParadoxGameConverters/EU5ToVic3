#ifndef COUNTRY_MAPPER_H
#define COUNTRY_MAPPER_H
#include "CountryMapping.h"
#include "Parser.h"
#include <filesystem>

namespace EU5
{
class Country;
}

namespace mappers
{
class CountryMapper: commonItems::parser
{
  public:
	CountryMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	void registerKnownVanillaV3Tag(const std::string& tag) { knownVanillaV3Tags.emplace(tag); }
	void registerReservedV3Tag(const std::string& tag) { reservedV3Tags.emplace(tag); }

	[[nodiscard]] std::optional<std::string> getV3Tag(const std::string& eu5Tag) const;
	[[nodiscard]] std::optional<std::string> getEU5Tag(const std::string& v3Tag) const;
	[[nodiscard]] std::optional<std::string> getFlagCode(const std::string& v3Tag) const;
	[[nodiscard]] bool tagIsDynamic(const std::string& tag) const;	 // alpha-digit-digit, eg. C01, T15
	[[nodiscard]] bool tagIsNonCanon(const std::string& tag) const; // both dynamic and imported, eg. Z0A, X0J
	[[nodiscard]] bool tagIsReserved(const std::string& tag) const { return reservedV3Tags.contains(tag); }

	[[nodiscard]] std::string assignV3TagToEU5Country(const std::shared_ptr<EU5::Country>& country);
	[[nodiscard]] std::string requestNewV3Tag();

	[[nodiscard]] const auto& getMappingRules() const { return countryMappingRules; }

	void relink(const std::string& eu5tag, const std::string& currentTag, const std::string& newTag);

  private:
	void registerKeys();

	[[nodiscard]] bool tagIsAlreadyAssigned(const std::string& v3Tag) const;
	[[nodiscard]] std::string generateNewTag();

	[[nodiscard]] static bool existsLocks(const std::set<std::string>& ruleLocks, const std::set<std::string>& countryKeys);
	[[nodiscard]] static std::optional<bool> existsBlock(const std::optional<std::string>& ruleString, const std::string& countryString);
	[[nodiscard]] std::string mapToTag(const std::string& eu5Tag, const std::optional<std::string>& v3Tag, const std::optional<std::string>& flagCode);

	std::vector<CountryMapping> countryMappingRules;
	std::map<std::string, std::string> eu5TagToV3TagMap;
	std::map<std::string, std::string> v3TagToEU5TagMap;
	std::map<std::string, std::string> v3FlagCodes; // v3 tag -> flagcode
	std::set<std::string> unmappedV3Tags;				// stuff we generate on the fly for decentralized countries.
	std::set<std::string> knownVanillaV3Tags;			// countries we import at game start. Includes names with potential for generated-collisions.
	std::set<std::string> dynamicallyGeneratedTags; // stuff we created ourselves. Safe to delete if needed.
	std::set<std::string> reservedV3Tags;				// Decentralized World and vanilla dynamic tags (D00..). Nobody from EU5 gets these.

	// Generated tags go X00..X99, W00..A99, then X0A..A9Z. Z and Y are left alone for Decentralized World and other converters.
	char generatedV3TagPrefix = 'X';
	int generatedV3TagSuffix = 0; // 0..99 for two digits, 0..259 for a digit and a letter.
	bool generatingAlphaSuffixes = false;
};
} // namespace mappers

#endif // COUNTRY_MAPPER_H
