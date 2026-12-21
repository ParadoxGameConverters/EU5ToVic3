#ifndef V3_FLAG_CRAFTER_H
#define V3_FLAG_CRAFTER_H
#include "CoatOfArms.h"
#include "Color.h"
#include "Date.h"
#include "ModLoader/ModFilesystem.h"
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* EU5 flags are coats of arms, the very same Jomini CoA script Vic3 reads, so we carry them over as text and paint nothing.
 *
 * For every country, in order:
 *  1. Vanilla Vic3 tags with a flag (a flag definition list or a coat of arms named after the tag) keep it.
 *  2. A flag_code from country_mappings.txt that names a Vic3 coat of arms gets used.
 *  3. The EU5 country's own coat of arms: the save's flag key, through EU5's flag definition lists as far as we can evaluate them, into a
 *     coat of arms that we translate to Vic3 (and its subs' parents with it). If EU5 would show a different coat for a monarchy, a republic
 *     or a theocracy, those become Vic3 flag variants with Vic3's own government triggers. For the republic, EU5's revolutionary republic
 *     flag (Alba's Napoleonic tricolor rather than its civic cross) comes first, as Vic3's republics are 19th century ones. A country that
 *     is a revolutionary republic in the save uses that flag from the start anyway. Every carried coat gets the four Vic3 variants as
 *     well: monarchy and republic (EU5's own if it has one, otherwise a tricolor of the coat's colors with its main charge), and communist
 *     and fascist, crafted from the coat's colors and charge.
 *  4. Anyone still flagless (generated decentralized nations, broken saves) gets a plain coat made from their map color. Never nothing.
 *
 * Translating a coat: patterns and emblems Vic3 has by name stay. If Vic3 has it under another extension (pattern_solid.dds vs .tga) we
 * use Vic3's. Otherwise we take EU5's own texture from the user's EU5 installation into the mod - only those our coats draw with, so
 * Vic3 doesn't end up with a pile of identical lions. Only a texture EU5 doesn't have either (a removed mod's) gets a Vic3 stand-in: the
 * one sharing the longest word of its name, and failing that pattern_solid for patterns, a plain roundel for emblems. Named colors Vic3 knows stay
 * named, the rest become rgb literals of EU5's values. Our coats are prefixed eu5_ so they never collide with Vic3's own.
 */

namespace EU5
{
class CoatOfArms;
class CoatOfArmsLoader;
class Emblem;
class EmblemInstance;
class FlagDefinitionLoader;
struct CoAContext;
} // namespace EU5
namespace mappers
{
class CountryMapper;
}
namespace V3
{
class Country;
class FlagCrafter
{
  public:
	enum FLAGTYPE
	{
		Default,
		Republic,
		Monarchy,
		Theocracy,
		Communist,
		Fascist
	};

	FlagCrafter() = default;

	void loadAvailableFlags(const commonItems::ModFilesystem& modFS);
	void loadEU5Textures(const commonItems::ModFilesystem& eu5FS);
	void distributeAvailableFlags(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const mappers::CountryMapper& countryMapper,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 const std::string& currentAge,
		 const date& currentDate);

	[[nodiscard]] const auto& getCoatsOfArms() const { return coatsOfArms; }
	[[nodiscard]] const auto& getEU5TexturesToCopy() const { return eu5TexturesToCopy; }

  private:
	[[nodiscard]] static EmblemInstance translateInstance(const EU5::EmblemInstance& eu5Instance);
	[[nodiscard]] static int getAgeNumber(const std::string& age);
	[[nodiscard]] bool tryAssigningFlagViaValue(const std::shared_ptr<Country>& country, const std::string& value) const;
	[[nodiscard]] bool tryAssigningEU5Flag(const std::shared_ptr<Country>& country,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 const EU5::CoAContext& baseContext);
	void addCraftedVariants(const std::shared_ptr<Country>& country, const std::string& coaKey);
	void craftCustomFlag(const std::shared_ptr<Country>& country);
	void paintCustomCoA(CoatOfArms& coa, unsigned int index);
	// EU5's colonies use their own flag with their overlord's in the canton. Returns how many got one.
	int addOverlordCantons(const std::map<std::string, std::shared_ptr<Country>>& countries, const std::vector<std::shared_ptr<Country>>& colonies);
	void reportTextures() const;
	[[nodiscard]] std::optional<std::string> craftVariant(FLAGTYPE flagType, const std::string& baseCoAKey);
	// The base coat's main charge centered and in its colors, and if it's textured.
	[[nodiscard]] static std::pair<std::optional<Emblem>, bool> getVariantCharge(const CoatOfArms& base, const std::string& color1, const std::string& color2);
	void craftRepublicVariant(CoatOfArms& variant,
		 const std::optional<Emblem>& charge,
		 bool texturedCharge,
		 const std::string& baseCoAKey,
		 const std::string& color1,
		 const std::string& color2,
		 const std::string& color3) const;
	void craftCommunistVariant(CoatOfArms& variant, std::optional<Emblem>& charge, bool texturedCharge, const std::string& red, const std::string& yellow) const;
	void craftFascistVariant(CoatOfArms& variant,
		 std::optional<Emblem>& charge,
		 bool texturedCharge,
		 const std::string& color1,
		 const std::string& white,
		 const std::string& black) const;
	[[nodiscard]] static std::optional<std::pair<Emblem, bool>> getMainCharge(const CoatOfArms& coa); // the charge, and if it's textured
	[[nodiscard]] static std::string namedColor(const std::string& name, const commonItems::Color& fallback);
	[[nodiscard]] static std::string getBaseColor(const CoatOfArms& base, const std::string& colorKey, const std::string& fallback);
	[[nodiscard]] std::optional<Emblem> placeCharge(const std::string& texture,
		 const std::string& color,
		 const std::vector<double>& position,
		 double scale) const;

	[[nodiscard]] static EU5::CoAContext getVariantContext(const EU5::CoAContext& context, const std::string& government);
	[[nodiscard]] std::optional<std::string> importVariantCoA(const std::string& flagKey,
		 const std::string& eu5Key,
		 const EU5::CoAContext& variantContext,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
		 const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] std::optional<std::string> importEU5CoA(const std::string& eu5Key,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] CoatOfArms translateCoA(const EU5::CoatOfArms& eu5CoA,
		 const std::string& eu5Key,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] std::string translatePattern(const std::string& eu5Pattern, const std::string& eu5Key);
	void translateSubs(const EU5::CoatOfArms& eu5CoA,
		 const std::string& eu5Key,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 CoatOfArms& coa);
	void translateEmblem(const EU5::Emblem& eu5Emblem,
		 const std::string& folder,
		 const std::string& eu5Key,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 CoatOfArms& coa);
	[[nodiscard]] std::optional<std::string> translateTexture(const std::string& folder, const std::string& texture);
	[[nodiscard]] std::optional<std::string> findKnownTexture(const std::string& folder, const std::string& texture) const;
	[[nodiscard]] std::optional<std::pair<std::string, std::string>> findTextureByName(const std::string& folder, const std::string& texture) const;
	[[nodiscard]] static std::vector<std::string> getNameWords(const std::string& texture);
	[[nodiscard]] std::optional<std::string> translateColor(const std::string& color, const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] std::string getFallbackPattern() const;
	[[nodiscard]] std::optional<std::string> getFallbackEmblem() const;

	std::set<std::string> knownFlags;																		// Vic3 coats of arms
	std::set<std::string> knownFlagLists;																	// Vic3 flag definition lists, by tag
	std::map<std::string, std::set<std::string>> knownTextures;										// folder -> texture file names, Vic3's (and the blankMod's)
	std::map<std::string, std::map<std::string, std::filesystem::path>> eu5Textures;			// folder -> texture file name -> where it is in EU5
	std::map<std::string, std::map<std::string, std::filesystem::path>> eu5TexturesToCopy; // the ones our coats draw with

	std::map<std::string, CoatOfArms> coatsOfArms;															 // eu5_SWE -> the coat we'll write
	std::set<std::string> failedCoAs;																			 // EU5 keys we couldn't carry over, so we don't try twice.
	std::set<std::string> coAsInProgress;																		 // guards against coats that are each other's parents.
	std::map<std::string, std::map<std::string, std::optional<std::string>>> resolvedTextures; // folder -> EU5 texture -> Vic3's, or none

	// Distinct EU5 textures, by how we got them a Vic3 one.
	int renamedTextures = 0;
	int copiedTextures = 0;
	int namedTextures = 0;
	int fallbackTextures = 0;
	int convertedColors = 0;
};
} // namespace V3

#endif // V3_FLAG_CRAFTER_H
