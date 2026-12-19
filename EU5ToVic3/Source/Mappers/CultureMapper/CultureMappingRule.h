#ifndef CULTURE_MAPPING_RULE_H
#define CULTURE_MAPPING_RULE_H
#include "Parser.h"
#include <set>

namespace EU5
{
class CultureLoader;
class ReligionLoader;
} // namespace EU5

namespace V3
{
class ClayManager;
}

namespace mappers
{
class CultureMappingRule: commonItems::parser
{
  public:
	CultureMappingRule() = default;

	void loadMappingRules(std::istream& theStream);
	void loadMappingRules(const std::string& theString);

	[[nodiscard]] auto getV3Culture() const { return v3culture; }
	[[nodiscard]] auto getCultures() const { return cultures; }
	[[nodiscard]] auto getCultureGroups() const { return cultureGroups; }
	[[nodiscard]] auto getLanguages() const { return languages; }
	[[nodiscard]] auto getDialects() const { return dialects; }
	[[nodiscard]] auto getReligions() const { return religions; }
	[[nodiscard]] auto getReligionGroups() const { return religionGroups; }
	[[nodiscard]] auto getRegions() const { return regions; }
	[[nodiscard]] auto getOwners() const { return owners; }
	[[nodiscard]] auto getRequestedMacros() const { return requestedMacros; }
	[[nodiscard]] auto getNeoCultureOverride() const { return neocultureOverride; }

	[[nodiscard]] std::optional<std::string> cultureMatch(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& eu5culture,
		 const std::string& eu5religion,
		 const std::string& v3state,
		 const std::string& v3ownerTag) const;

	[[nodiscard]] std::optional<std::string> cultureRegionalMatch(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& eu5culture,
		 const std::string& eu5religion,
		 const std::string& v3state,
		 const std::string& v3ownerTag) const;

	[[nodiscard]] std::optional<std::string> cultureNonRegionalNonReligiousMatch(const V3::ClayManager& clayManager,
		 const EU5::CultureLoader& cultureLoader,
		 const EU5::ReligionLoader& religionLoader,
		 const std::string& eu5culture,
		 const std::string& eu5religion,
		 const std::string& v3state,
		 const std::string& v3ownerTag) const;

  private:
	void registerKeys();

	[[nodiscard]] bool cultureFits(const EU5::CultureLoader& cultureLoader, const std::string& eu5culture) const;
	[[nodiscard]] bool ownerFits(const std::string& v3ownerTag) const;
	[[nodiscard]] bool religionFits(const EU5::ReligionLoader& religionLoader, const std::string& eu5religion) const;
	[[nodiscard]] bool regionFits(const V3::ClayManager& clayManager, const std::string& v3state) const;

	std::string v3culture;					  // vic3
	std::set<std::string> cultures;		  // eu5
	std::set<std::string> cultureGroups;  // eu5, matches if the culture is in ANY of these, EU5 cultures can be in several groups.
	std::set<std::string> languages;		  // eu5, matches the culture's language, whether it speaks it outright or through a dialect.
	std::set<std::string> dialects;		  // eu5, matches only cultures speaking that dialect.
	std::set<std::string> religions;		  // eu5
	std::set<std::string> religionGroups; // eu5
	std::set<std::string> regions;		  // vic3
	std::set<std::string> owners;			  // vic3
	// Links without a region will still match for suspicious matches looking for neocultures.
	// In practical terms, straight brazilian->brazilian link will match regardless of *where*.
	bool neocultureOverride = false;

	std::set<std::string> requestedMacros;
};
} // namespace mappers

#endif // CULTURE_MAPPING_RULE_H
