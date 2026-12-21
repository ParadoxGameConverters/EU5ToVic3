#ifndef EU5_COUNTRY_H
#define EU5_COUNTRY_H
#include "Color.h"
#include "Date.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* An EU5 country, from countries={ database={ 3={ ... } } }. The tag does NOT live inside the block; it's in countries={ tags={ 3=SWE } },
 * and country_name inside the block is the name's localization key, which need not match the tag (CHI has country_name=YUA while the
 * Yuan hold the mandate). So CountryManager hands us our tag and ID, and we parse the rest.
 *
 * As everywhere in the save, cultures, religions, characters and locations are IDs. Names, tags and pointers are filed by the linker.
 */

namespace EU5
{
class Location;
class Character;
class Country: commonItems::parser
{
  public:
	Country() = default;
	Country(std::string theTag, int theID);
	Country(std::istream& theStream, int theID);

	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?

	// parsed data
	[[nodiscard]] const auto& getTag() const { return tag; }
	[[nodiscard]] auto getID() const { return countryID; }
	[[nodiscard]] const auto& getNameKey() const { return nameKey; }
	[[nodiscard]] const auto& getAdjectiveKey() const { return adjectiveKey; }
	[[nodiscard]] const auto& getPlayerGivenName() const { return playerGivenName; } // plain text, not a loc key
	[[nodiscard]] const auto& getFlagKey() const { return flagKey; }
	[[nodiscard]] const auto& getDefinition() const { return definition; }
	[[nodiscard]] const auto& getCountryType() const { return countryType; } // Real, Pirates, Mercenaries...
	[[nodiscard]] const auto& getCountryRank() const { return countryRank; } // rank_county, rank_duchy, rank_kingdom, rank_empire
	[[nodiscard]] const auto& getGovernmentType() const { return governmentType; }
	[[nodiscard]] const auto& getHeirSelection() const { return heirSelection; }
	[[nodiscard]] const auto& getLaws() const { return laws; } // law, active policy
	[[nodiscard]] const auto& getReforms() const { return reforms; }
	[[nodiscard]] const auto& getPrivileges() const { return privileges; }
	[[nodiscard]] const auto& getSocietalValues() const { return societalValues; }
	[[nodiscard]] const auto& getPrimaryCultureID() const { return primaryCultureID; }
	[[nodiscard]] const auto& getAcceptedCultureIDs() const { return acceptedCultureIDs; }
	[[nodiscard]] const auto& getToleratedCultureIDs() const { return toleratedCultureIDs; }
	[[nodiscard]] const auto& getReligionID() const { return religionID; }
	[[nodiscard]] const auto& getCapitalID() const { return capitalID; }
	[[nodiscard]] const auto& getRulerID() const { return rulerID; }
	[[nodiscard]] const auto& getHeirID() const { return heirID; }
	[[nodiscard]] const auto& getConsortID() const { return consortID; }
	[[nodiscard]] const auto& getOwnedLocationIDs() const { return ownedLocationIDs; }
	[[nodiscard]] const auto& getCoreLocationIDs() const { return coreLocationIDs; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getCourtLanguage() const { return courtLanguage; }
	[[nodiscard]] const auto& getAdvances() const { return advances; }
	[[nodiscard]] const auto& getInstitutions() const { return institutions; }
	[[nodiscard]] const auto& getFlags() const { return flags; } // EU5 variables, the closest thing to EU4 country flags.
	[[nodiscard]] auto getGreatPowerRank() const { return greatPowerRank; }
	[[nodiscard]] auto getScorePlace() const { return scorePlace; }
	[[nodiscard]] auto getPrestige() const { return prestige; } // -100 to 100.
	[[nodiscard]] auto getStability() const { return stability; }
	[[nodiscard]] auto getGold() const { return gold; }
	[[nodiscard]] auto getMonthlyGoldIncome() const { return monthlyGoldIncome; } // last month's, gross: taxes, tariffs, trade...
	[[nodiscard]] auto getDebt() const { return debt; }									// loans and government bonds, from the loan manager.
	[[nodiscard]] auto getCredit() const { return credit; }								// what we lent out, paid back when we convert.
	[[nodiscard]] auto getPopulation() const { return population; }					// last month's, in thousands.
	[[nodiscard]] auto getStartingTechLevel() const { return startingTechLevel; }
	[[nodiscard]] const auto& getLibertyDesire() const { return libertyDesire; } // 0-100, only subjects have one, if that.

	// linked data
	[[nodiscard]] std::string getName(const std::string& language) const;
	[[nodiscard]] std::string getAdjective(const std::string& language) const;
	[[nodiscard]] const auto& getAllNameLocalizations() const { return namesByLanguage; }
	[[nodiscard]] const auto& getAllAdjectiveLocalizations() const { return adjectivesByLanguage; }
	[[nodiscard]] const auto& getPrimaryCulture() const { return primaryCulture; }
	[[nodiscard]] const auto& getAcceptedCultures() const { return acceptedCultures; }
	[[nodiscard]] const auto& getToleratedCultures() const { return toleratedCultures; }
	[[nodiscard]] const auto& getReligion() const { return religion; }
	[[nodiscard]] const auto& getLocations() const { return locations; }
	[[nodiscard]] const auto& getCapital() const { return capital; }
	[[nodiscard]] const auto& getRuler() const { return ruler; }
	[[nodiscard]] const auto& getHeir() const { return heir; }
	[[nodiscard]] const auto& getConsort() const { return consort; }
	[[nodiscard]] const auto& getCommanders() const { return commanders; }
	[[nodiscard]] const auto& getOverlord() const { return overlord; }
	[[nodiscard]] const auto& getSubjectType() const { return subjectType; }
	// EU5's colonial subjects. EU4 had colonial nations as a government flag, EU5 has them as subject types.
	[[nodiscard]] bool isColony() const { return subjectType == "colonial_nation" || subjectType == "conquistador"; }
	[[nodiscard]] bool isTradeCompany() const { return subjectType == "trade_company"; }
	[[nodiscard]] const auto& getSubjects() const { return subjects; }
	[[nodiscard]] const auto& getAllies() const { return allies; }
	[[nodiscard]] const auto& getRivals() const { return rivals; }
	[[nodiscard]] const auto& getTruces() const { return truces; } // target tag -> expiry date
	[[nodiscard]] auto isHREmperor() const { return hreEmperor; }
	[[nodiscard]] auto isInHRE() const { return inHRE; } // the emperor too.
	[[nodiscard]] auto isHREElector() const { return hreElector; }
	[[nodiscard]] auto isCelestialEmperor() const { return celestialEmperor; } // leads the Middle Kingdom
	// The player repainted us in EU5, so our EU5 color beats the vanilla Vic3 one.
	[[nodiscard]] auto hasCustomColor() const { return customColor; }
	// We go by a name of our own choosing - one the player typed in, or another country's (a dynasty's or a formable's). It beats the
	// vanilla Vic3 name for us, and keeps a colony under its overlord from being swapped for a colonial tag.
	[[nodiscard]] auto hasCustomName() const { return customName; }
	[[nodiscard]] bool hasCores() const { return !coreLocationIDs.empty(); }
	[[nodiscard]] auto getAdmTech() const { return admTech; } // age-weighted advances, see AdvanceLoader.
	[[nodiscard]] auto getDipTech() const { return dipTech; }
	[[nodiscard]] auto getMilTech() const { return milTech; }
	[[nodiscard]] auto getAge() const { return age; } // the latest age we researched anything from, 0 if nothing at all.
	[[nodiscard]] bool isGP() const;
	[[nodiscard]] double getLiteracy() const;				 // 0-100, our people's literacy, weighted by pop size.
	[[nodiscard]] double getAverageDevelopment() const; // over our locations.
	[[nodiscard]] bool ownsRawMaterial(const std::string& rawMaterial) const;
	// societal_values={ serfdom_vs_free_subjects=-60 } means we lean towards serfdom. Each value we lean on far enough gives us its side's
	// name: serfdom, free_subjects, centralization, decentralization...
	[[nodiscard]] std::set<std::string> getSocietalValueLeanings() const;
	// Everything about how we're governed, in one bag: government type, laws, policies, reforms, privileges, societal value leanings.
	// EU5 has no idea groups, so this is what says what kind of country we are: idea_effects, law_map and ig_ideologies all match
	// their EU5 names against it, whatever category they file them under. Vanilla names don't overlap, so a name means one thing.
	// Mods may break that: Festival 1337 adds an ultramontanism societal value, and ultramontanism is also a vanilla church policy.
	[[nodiscard]] std::set<std::string> getGovernmentElements() const;

	void setTag(const std::string& theTag) { tag = theTag; }
	// We become the country of that tag, as a shogun uniting Japan becomes Japan: its name, flag and color come with the tag. Our color
	// would read as a repaint, and the shogun's own color is no choice of the player's.
	void takeTag(const std::string& theTag);
	// Someone we deal with now goes by another tag.
	void retagRelation(const std::string& oldTag, const std::string& newTag);
	void setID(const int theID) { countryID = theID; }
	void setLocalizationName(const std::string& language, const std::string& name) { namesByLanguage[language] = name; }
	void setLocalizationAdjective(const std::string& language, const std::string& adjective) { adjectivesByLanguage[language] = adjective; }
	// Overwrites the localized names with what the player typed in, if anything. Run it after the localizations are in.
	void applyPlayerGivenName();
	void addFlag(const std::string& flag) { flags.emplace(flag); }
	void addReform(const std::string& reform) { reforms.emplace(reform); }
	void setPrimaryCulture(const std::string& theCulture) { primaryCulture = theCulture; }
	void addAcceptedCulture(const std::string& theCulture) { acceptedCultures.emplace(theCulture); }
	void addToleratedCulture(const std::string& theCulture) { toleratedCultures.emplace(theCulture); }
	void setReligion(const std::string& theReligion) { religion = theReligion; }
	void addLocation(const std::shared_ptr<Location>& theLocation) { locations.emplace_back(theLocation); }
	void setCapital(const std::string& theCapital) { capital = theCapital; }
	void setRuler(const std::shared_ptr<Character>& theRuler) { ruler = theRuler; }
	void setHeir(const std::shared_ptr<Character>& theHeir) { heir = theHeir; }
	void setConsort(const std::shared_ptr<Character>& theConsort) { consort = theConsort; }
	void addCommander(const std::shared_ptr<Character>& theCommander) { commanders.emplace_back(theCommander); }
	void setOverlord(const std::string& theOverlord, const std::string& theSubjectType);
	void addSubject(const std::string& theSubject) { subjects.emplace(theSubject); }
	void addAlly(const std::string& theAlly) { allies.emplace(theAlly); }
	void addRival(const std::string& theRival) { rivals.emplace(theRival); }
	void addTruce(const std::string& theTarget, const date& theExpiry) { truces[theTarget] = theExpiry; }
	void setHREmperor() { hreEmperor = true; }
	void setInHRE() { inHRE = true; }
	void setHREElector() { hreElector = true; }
	void setCelestialEmperor() { celestialEmperor = true; }
	void setCustomColor() { customColor = true; }
	void setCustomName() { customName = true; }
	// Takes the target's locations, cores and subjects, and averages techs by land. The target is left an empty husk for
	// filterDeadNations. Locations, their cores and the subjects' own overlord are the country manager's to fix.
	void eatCountry(Country& target);
	void setAssimilatorID(const int theID) { assimilatorID = theID; }
	[[nodiscard]] const auto& getAssimilatorID() const { return assimilatorID; } // who ate us.
	// Hands one of our locations over to the receiver, with its people and our core on it.
	void giveLocation(const std::shared_ptr<Location>& location, Country& receiver);
	void clearOverlord()
	{
		overlord.clear();
		subjectType.clear();
	}
	void removeSubject(const std::string& theSubject) { subjects.erase(theSubject); }
	void setDebt(const double theDebt) { debt = theDebt; }
	void setCredit(const double theCredit) { credit = theCredit; }
	void setAge(const int theAge) { age = theAge; }
	void setTechs(const double theAdmTech, const double theDipTech, const double theMilTech)
	{
		admTech = theAdmTech;
		dipTech = theDipTech;
		milTech = theMilTech;
	}

  private:
	void registerKeys();
	void registerStandingKeys();
	void registerSubParserKeys();
	void registerGovernmentKeys();
	void clearAllRegisteredKeywords();

	parser rankParser;
	parser governmentParser;
	parser lawsParser;
	parser currencyParser;
	parser variablesParser;
	parser flagParser;
	parser scoreParser;

	std::string tag;
	int countryID = 0;
	std::optional<int> assimilatorID;

	std::string nameKey;		  // country_name, a loc key
	std::string adjectiveKey; // only formed and renamed countries carry one, others use nameKey_ADJ
	std::string playerGivenName;
	std::string flagKey;
	std::string definition; // the in_game/setup/countries entry
	std::string countryType;
	std::string countryRank;
	std::string governmentType;
	std::string heirSelection;
	std::map<std::string, std::string> laws; // law, policy
	std::set<std::string> reforms;
	std::set<std::string> privileges;
	std::map<std::string, int> societalValues; // centralization_vs_decentralization = 25. -999 means not applicable.
	std::optional<int> primaryCultureID;
	std::set<int> acceptedCultureIDs;
	std::set<int> toleratedCultureIDs;
	std::optional<int> religionID;
	std::optional<int> capitalID;
	std::optional<int> rulerID;
	std::optional<int> heirID;
	std::optional<int> consortID;
	std::vector<int> ownedLocationIDs;
	std::set<int> coreLocationIDs;
	std::optional<commonItems::Color> color;
	std::string courtLanguage;
	std::set<std::string> advances;
	std::set<std::string> institutions;
	std::set<std::string> flags;
	int greatPowerRank = 0;
	int scorePlace = 0;
	double prestige = 0;
	double stability = 0;
	double gold = 0;
	double monthlyGoldIncome = 0;
	double debt = 0;
	double credit = 0;
	double population = 0;
	int startingTechLevel = 0;
	std::optional<double> libertyDesire;

	// linked data
	std::map<std::string, std::string> namesByLanguage;		// language, name
	std::map<std::string, std::string> adjectivesByLanguage; // language, adjective
	std::string primaryCulture;
	std::set<std::string> acceptedCultures;
	std::set<std::string> toleratedCultures;
	std::string religion;
	std::vector<std::shared_ptr<Location>> locations;
	std::string capital; // location name
	std::shared_ptr<Character> ruler;
	std::shared_ptr<Character> heir;
	std::shared_ptr<Character> consort;
	std::vector<std::shared_ptr<Character>> commanders; // living generals, admirals and explorers, not the ruler or heir.
	std::string overlord;
	std::string subjectType;
	std::set<std::string> subjects;
	std::set<std::string> allies;
	std::set<std::string> rivals;
	std::map<std::string, date> truces;
	bool hreEmperor = false;
	bool inHRE = false;
	bool hreElector = false;
	bool celestialEmperor = false;
	bool customColor = false;
	bool customName = false;
	double admTech = 0;
	double dipTech = 0;
	double milTech = 0;
	int age = 0;
};
} // namespace EU5

#endif // EU5_COUNTRY_H
