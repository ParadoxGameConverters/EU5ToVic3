#ifndef COUNTRY_MAPPER_H
#define COUNTRY_MAPPER_H
#include "CountryMapping.h"
#include "Helpers/LocKeyRegistry.h"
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
	void setLocKeyRegistry(const std::shared_ptr<helpers::LocKeyRegistry>& registry) { locKeys = registry; }

	[[nodiscard]] std::optional<std::string> getV3Tag(const std::string& eu5Tag) const;
	[[nodiscard]] std::optional<std::string> getEU5Tag(const std::string& v3Tag) const;
	[[nodiscard]] bool tagIsDynamic(const std::string& tag) const { return dynamicallyGeneratedTags.contains(tag); } // we generated it: X01, X0A
	[[nodiscard]] bool tagIsReserved(const std::string& tag) const { return reservedV3Tags.contains(tag); }

	[[nodiscard]] std::string assignV3TagToEU5Country(const std::shared_ptr<EU5::Country>& country);
	[[nodiscard]] std::string requestNewV3Tag();

	[[nodiscard]] const auto& getMappingRules() const { return countryMappingRules; }

	void relink(const std::string& eu5tag, const std::string& currentTag, const std::string& newTag);

  private:
	void registerKeys();

	[[nodiscard]] bool tagIsAlreadyAssigned(const std::string& v3Tag) const;
	[[nodiscard]] bool tagLocKeysAreFree(const std::string& v3Tag) const;
	[[nodiscard]] std::string generateNewTag();

	[[nodiscard]] std::string mapToTag(const std::string& eu5Tag, const std::optional<std::string>& v3Tag);

	std::vector<CountryMapping> countryMappingRules;
	std::map<std::string, std::string> eu5TagToV3TagMap;
	std::map<std::string, std::string> v3TagToEU5TagMap;
	std::set<std::string> unmappedV3Tags;				  // stuff we generate on the fly for decentralized countries.
	std::set<std::string> knownVanillaV3Tags;			  // countries we import at game start. Includes names with potential for generated-collisions.
	std::set<std::string> dynamicallyGeneratedTags;	  // stuff we created ourselves. Safe to delete if needed.
	std::shared_ptr<helpers::LocKeyRegistry> locKeys; // a generated tag's name and adjective may not take the place of the game's texts
	std::set<std::string> reservedV3Tags;				  // Decentralized World and vanilla dynamic tags (D00..). Nobody from EU5 gets these.

	// Generated tags go X00..X99, W00..A99, then X0A..A9Z. Z and Y are left alone for Decentralized World and other converters.
	char generatedV3TagPrefix = 'X';
	int generatedV3TagSuffix = 0; // 0..99 for two digits, 0..259 for a digit and a letter.
	bool generatingAlphaSuffixes = false;
};
} // namespace mappers

#endif // COUNTRY_MAPPER_H
