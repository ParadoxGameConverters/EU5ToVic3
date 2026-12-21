#ifndef CONFIGURATION_H
#define CONFIGURATION_H
#include "ConverterVersion.h"
#include "Parser.h"

class Configuration: commonItems::parser
{
  public:
	Configuration() = default;
	explicit Configuration(const commonItems::ConverterVersion& converterVersion);
	explicit Configuration(std::istream& theStream, const commonItems::ConverterVersion& converterVersion);

	enum class STARTDATE
	{
		Vanilla = 1,
		Dynamic = 2
	};

	enum class EUROCENTRISM
	{
		EuroCentric = 1,
		VanillaImport = 2
	};

	enum class FORMBLOCS
	{
		Enabled = 1,
		Disabled = 2,
		HREOnly = 3
	};

	enum class ECONOMY
	{
		CivLevel = 1,		 // Westernization (civ level) says how industrial a country is.
		DevPopVanilla = 2, // EU5 development per vanilla Vic3 person says it.
		DevPopActual = 3	 // EU5 development per converted person says it.
	};

	enum class DEADCORES
	{
		LeaveAll = 1,	// Landless nations stay, as releasables.
		DeadCores = 2, // Landless nations whose people nobody else holds on their cores go.
		AllCores = 3	// Landless nations go.
	};

	enum class COLONIALCLEANUP
	{
		None = 1,	 // The New World stays the patchwork it was in the save.
		Cleanup = 2, // Colonial powers hand the land reaching their colonies over to them.
		Extreme = 3	 // As above, with one colony per region and colonizer, which also takes the colonizer's land there that nothing reaches.
	};

	enum class POPULATION
	{
		Save = 1,	// EU5 pops as they are in the save, summed into Vic3 states.
		Vanilla = 2 // Vanilla Vic3 state population, recolored with EU5 cultures and religions.
	};

	struct ConfigBlock
	{
		STARTDATE startDate = STARTDATE::Vanilla;
		POPULATION population = POPULATION::Save;
		DEADCORES removeType = DEADCORES::DeadCores;
		EUROCENTRISM euroCentric = EUROCENTRISM::VanillaImport;
		FORMBLOCS formBlocs = FORMBLOCS::Enabled;
		ECONOMY economy = ECONOMY::CivLevel;
		bool downTiers = true;
		COLONIALCLEANUP colonialCleanup = COLONIALCLEANUP::Cleanup;
		bool absorbColonies = false;
		bool worldConsolidation = true;
		double populationMultiplier = 1.0;
	} configBlock;

	void setOutputName(const std::filesystem::path& name) { outputName = name; }
	void setVanillaStartDate() { configBlock.startDate = STARTDATE::Vanilla; }
	void setEurocentric() { configBlock.euroCentric = EUROCENTRISM::EuroCentric; }

	[[nodiscard]] const auto& getEU5SaveGamePath() const { return EU5SaveGamePath; }
	[[nodiscard]] const auto& getEU5Path() const { return EU5Path; }
	[[nodiscard]] const auto& getEU5DocumentsPath() const { return EU5DocumentsPath; }
	[[nodiscard]] const auto& getEU5SteamModPath() const { return EU5SteamModPath; }
	[[nodiscard]] const auto& getVic3Path() const { return Vic3Path; }
	[[nodiscard]] const auto& getOutputName() const { return outputName; }
	[[nodiscard]] const auto& getEU5Version() const { return EU5Version; }
	[[nodiscard]] const auto& getVic3Version() const { return Vic3Version; }

  private:
	void registerKeys();
	void registerPathKeys();
	void registerOptionKeys();
	void parseStartDate(std::istream& theStream);
	void parseRemoveType(std::istream& theStream);
	void parsePopulation(std::istream& theStream);
	void parseEuroCentrism(std::istream& theStream);
	void parseFormBlocs(std::istream& theStream);
	void parseEconomy(std::istream& theStream);
	void parsePopulationMultiplier(std::istream& theStream);
	void verifyEU5Path();
	void verifyVic3Path();
	void setOutputName();
	void verifyVic3Version(const commonItems::ConverterVersion& converterVersion);
	void verifyEU5Version(const commonItems::ConverterVersion& converterVersion);
	[[nodiscard]] bool predatesEU5Executable(const std::filesystem::path& file) const;

	// options from configuration.txt
	std::filesystem::path EU5SaveGamePath;
	std::filesystem::path EU5Path;
	std::filesystem::path EU5DocumentsPath;
	std::filesystem::path EU5SteamModPath;
	std::filesystem::path Vic3Path;
	std::filesystem::path outputName;
	std::optional<GameVersion> EU5Version;
	std::optional<GameVersion> Vic3Version;
};

#endif // CONFIGURATION_H
