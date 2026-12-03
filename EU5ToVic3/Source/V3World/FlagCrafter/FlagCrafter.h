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

/* EU4ToVic3's FlagCrafter painted TGAs out of EU4 flag colors and emblems. EU5 has none of that: its flags are coats of arms, the very same
 * Jomini CoA script Vic3 reads, so we carry them over as text. No pixels get harmed.
 *
 * For every country, in order:
 *  1. Vanilla Vic3 tags with a flag (a flag definition list or a coat of arms named after the tag) keep it. Same as EU4ToVic3.
 *  2. A flag_code from country_mappings.txt that names a Vic3 coat of arms gets used.
 *  3. The EU5 country's own coat of arms: the save's flag key, through EU5's flag definition lists as far as we can evaluate them, into a
 *     coat of arms that we translate to Vic3 (and its subs' parents with it). If EU5 would show a different coat for a monarchy, a republic
 *     or a theocracy, those become Vic3 flag variants with Vic3's own government triggers, as EU4ToVic3 did with its _republic/_monarchy.
 *  4. Anyone still flagless (generated decentralized nations, broken saves) gets a plain coat made from their map color. Never nothing.
 *
 * Translating a coat: patterns and emblems Vic3 has by name stay. If Vic3 has it under another extension (pattern_solid.dds vs .tga) we
 * use Vic3's. Otherwise we copy EU5's own .dds into the mod's gfx. Only when EU5 doesn't have it either (a removed mod) do we fall back:
 * pattern_solid for patterns, and emblems get dropped. Named colors Vic3 knows stay named, the rest become rgb literals of EU5's values.
 * Our coats are prefixed eu5_ so they never collide with Vic3's own.
 */

namespace EU5
{
class CoatOfArms;
class CoatOfArmsLoader;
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
		Theocracy
	};

	FlagCrafter() = default;

	void loadAvailableFlags(const commonItems::ModFilesystem& modFS);
	void distributeAvailableFlags(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const mappers::CountryMapper& countryMapper,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 const std::string& currentAge,
		 const date& currentDate);

	[[nodiscard]] const auto& getCoatsOfArms() const { return coatsOfArms; }
	[[nodiscard]] const auto& getTexturesToCopy() const { return texturesToCopy; } // gfx/coat_of_arms/... in our mod -> EU5 file

  private:
	[[nodiscard]] bool tryAssigningFlagViaValue(const std::shared_ptr<Country>& country, const std::string& value) const;
	[[nodiscard]] bool tryAssigningEU5Flag(const std::shared_ptr<Country>& country,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const EU5::FlagDefinitionLoader& flagDefinitionLoader,
		 const commonItems::Color::Factory& eu5ColorFactory,
		 const EU5::CoAContext& baseContext);
	void craftCustomFlag(const std::shared_ptr<Country>& country);

	[[nodiscard]] std::optional<std::string> importEU5CoA(const std::string& eu5Key,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] CoatOfArms translateCoA(const EU5::CoatOfArms& eu5CoA,
		 const std::string& eu5Key,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader,
		 const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] std::optional<std::string> translateTexture(const std::string& folder,
		 const std::string& texture,
		 const EU5::CoatOfArmsLoader& coatOfArmsLoader);
	[[nodiscard]] std::optional<std::string> translateColor(const std::string& color, const commonItems::Color::Factory& eu5ColorFactory);
	[[nodiscard]] std::string getFallbackPattern() const;

	std::set<std::string> knownFlags;									// Vic3 coats of arms
	std::set<std::string> knownFlagLists;								// Vic3 flag definition lists, by tag
	std::map<std::string, std::set<std::string>> knownTextures; // folder -> texture file names, Vic3's and those we copied over

	std::map<std::string, CoatOfArms> coatsOfArms;								  // eu5_SWE -> the coat we'll write
	std::set<std::string> failedCoAs;												  // EU5 keys we couldn't carry over, so we don't try twice.
	std::set<std::string> coAsInProgress;											  // guards against coats that are each other's parents.
	std::map<std::filesystem::path, std::filesystem::path> texturesToCopy; // gfx/coat_of_arms/colored_emblems/ce_x.dds -> EU5 file

	int copiedTextures = 0;
	int renamedTextures = 0;
	int droppedTextures = 0;
	int convertedColors = 0;
};
} // namespace V3

#endif // V3_FLAG_CRAFTER_H
