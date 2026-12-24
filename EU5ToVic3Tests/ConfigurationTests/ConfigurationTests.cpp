#include "Configuration.h"
#include "ConverterVersion.h"
#include "DatingData.h"
#include "gtest/gtest.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <gmock/gmock-matchers.h>
#include <sstream>
#include <stdexcept>

TEST(ConfigurationTests, BrokenEU5PathThrowsException)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installationBROKE\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;

	EXPECT_THROW(const auto configuration = Configuration(configurationInput, converterVersion), std::runtime_error);
}

TEST(ConfigurationTests, BrokenVic3PathThrowsException)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installationBROKE\"\n";
	const commonItems::ConverterVersion converterVersion;

	EXPECT_THROW(const auto configuration = Configuration(configurationInput, converterVersion), std::runtime_error);
}

TEST(ConfigurationTests, InstallationPathsCanBeUpdatedRetrieved)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n"; // updated with "/game/"
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ("TestFiles/eu5installation/game", configuration.getEU5Path());
	EXPECT_EQ("TestFiles/vic3installation/game", configuration.getVic3Path());
}

TEST(ConfigurationTests, SaveAndDocumentsPathCanBeRetrieved)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles\"\n";
	configurationInput << "SaveGame = \"C:\\autosave.eu5\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ("TestFiles", configuration.getEU5DocumentsPath());
#ifdef _MSC_BUILD
	EXPECT_EQ("C:\\autosave.eu5", configuration.getEU5SaveGamePath());
#else
	EXPECT_EQ("C:\\autosave.eu5", configuration.getEU5SaveGamePath());
#endif
}

TEST(ConfigurationTests, SaveGamePathWithCyrillicIsReadAsUTF8)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "SaveGame = \"C:\\Users\\\xD0\xA4\xD1\x91\xD0\xB4\xD0\xBE\xD1\x80\\autosave.eu5\"\n"; // Фёдор
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ(std::filesystem::path(u8"C:\\Users\\\u0424\u0451\u0434\u043E\u0440\\autosave.eu5"), configuration.getEU5SaveGamePath());
}

TEST(ConfigurationTests, OutputNameNormalizesSetsFromSavegameName)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "SaveGame = \"C:\\autosave.eu5\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

#ifdef _MSC_BUILD
	EXPECT_EQ("autosave", configuration.getOutputName());
#else
	EXPECT_EQ("C__autosave", configuration.getOutputName());
#endif
}

TEST(ConfigurationTests, OutputNameNormalizesItselfFromSavegameName)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "SaveGame = \"C:\\autosave - something.eu5\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

#ifdef _MSC_BUILD
	EXPECT_EQ("autosave___something", configuration.getOutputName());
#else
	EXPECT_EQ("C__autosave___something", configuration.getOutputName());
#endif
}

TEST(ConfigurationTests, OutputNameSetsFromOverrideName)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "SaveGame = \"C:\\autosave.eu5\"\n";
	configurationInput << "output_name = \"ddd\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ("ddd", configuration.getOutputName());
}

TEST(ConfigurationTests, OutputNameNormalizesItselfFromOverrideName)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "SaveGame = \"C:\\autosave - something.eu5\"\n";
	configurationInput << "output_name = \"ddd - something\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ("ddd___something", configuration.getOutputName());
}

TEST(ConfigurationTests, PopulationOptionsDefaultToSaveAndOne)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ(Configuration::POPULATION::Save, configuration.configBlock.population);
	EXPECT_DOUBLE_EQ(1.0, configuration.configBlock.populationMultiplier);
}

TEST(ConfigurationTests, PopulationOptionsCanBeSet)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "population = \"2\"\n";
	configurationInput << "population_multiplier = \"2.5\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ(Configuration::POPULATION::Vanilla, configuration.configBlock.population);
	EXPECT_DOUBLE_EQ(2.5, configuration.configBlock.populationMultiplier);
}

TEST(ConfigurationTests, PopulationMultiplierIsClamped)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "population_multiplier = \"100\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_DOUBLE_EQ(10.0, configuration.configBlock.populationMultiplier);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "population_multiplier = \"0\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	EXPECT_DOUBLE_EQ(0.1, configuration2.configBlock.populationMultiplier);
}

TEST(ConfigurationTests, GarbagePopulationOptionsDefaultWithWarnings)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "population = \"7\"\n";
	configurationInput << "population_multiplier = \"lots\"\n";
	const commonItems::ConverterVersion converterVersion;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Population option 7 is unknown, defaulting to EU5 save population.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Population multiplier lots is garbage, defaulting to 1.)"));
	EXPECT_EQ(Configuration::POPULATION::Save, configuration.configBlock.population);
	EXPECT_DOUBLE_EQ(1.0, configuration.configBlock.populationMultiplier);
}

TEST(ConfigurationTests, NonNumericPopulationOptionDefaultsWithWarning)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "population = \"vanilla\"\n";
	const commonItems::ConverterVersion converterVersion;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Population option vanilla is garbage, defaulting to EU5 save population.)"));
	EXPECT_EQ(Configuration::POPULATION::Save, configuration.configBlock.population);
}

TEST(ConfigurationTests, NonFinitePopulationMultiplierDefaultsWithWarning)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "population_multiplier = \"nan\"\n"; // std::stod happily parses this.
	const commonItems::ConverterVersion converterVersion;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Population multiplier nan is not a finite number, defaulting to 1.)"));
	EXPECT_DOUBLE_EQ(1.0, configuration.configBlock.populationMultiplier);
}

TEST(ConfigurationTests, StartDateCanBeSet)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "start_date = \"2\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	EXPECT_EQ(Configuration::STARTDATE::Dynamic, configuration.configBlock.startDate);
}

TEST(ConfigurationTests, GarbageStartDateDefaultsWithWarnings)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "start_date = \"tomorrow\"\n"; // Used to throw out of std::stoi.
	const commonItems::ConverterVersion converterVersion;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "start_date = \"9\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Start date option tomorrow is garbage, defaulting to vanilla start date.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Start date option 9 is unknown, defaulting to vanilla start date.)"));
	EXPECT_EQ(Configuration::STARTDATE::Vanilla, configuration.configBlock.startDate);
	EXPECT_EQ(Configuration::STARTDATE::Vanilla, configuration2.configBlock.startDate);
}

namespace
{
// EU5 1.4 (both the minimum and the maximum), as configurables/version.txt has it.
commonItems::ConverterVersion EU5Only14()
{
	std::stringstream versionInput;
	versionInput << "minSource = \"1.4\"\n";
	versionInput << "maxSource = \"1.4\"\n";
	commonItems::ConverterVersion converterVersion;
	converterVersion.loadVersion(versionInput);
	return converterVersion;
}

// Writes a documents folder whose continue_game.json is an hour younger or older than the test installation's eu5 executable.
void writeContinueGame(const std::filesystem::path& folder, const std::string& version, const std::chrono::hours& ageAgainstExe)
{
	std::filesystem::create_directories(folder);
	const auto continueGame = folder / "continue_game.json";
	std::ofstream(continueGame) << "{\n\t\"rawGameVersion\":\t\"" << version << "\"\n}\n";
	std::filesystem::last_write_time(continueGame, std::filesystem::last_write_time("TestFiles/eu5installation/binaries/eu5") + ageAgainstExe);
}
} // namespace

TEST(ConfigurationTests, EU5VersionIsReadFromContinueGameSavedAfterTheUpdate)
{
	writeContinueGame("TestFiles/eu5documentsFresh", "1.4.9", std::chrono::hours(1));
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles/eu5documentsFresh\"\n";
	const auto configuration = Configuration(configurationInput, EU5Only14());

	ASSERT_TRUE(configuration.getEU5Version());
	EXPECT_EQ("1.4.9", configuration.getEU5Version()->toShortString());
}

TEST(ConfigurationTests, TooOldEU5VersionFromContinueGameSavedAfterTheUpdateThrowsException)
{
	writeContinueGame("TestFiles/eu5documentsFreshOld", "1.3.1", std::chrono::hours(1));
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles/eu5documentsFreshOld\"\n";

	EXPECT_THROW(const auto configuration = Configuration(configurationInput, EU5Only14()), std::runtime_error);
}

TEST(ConfigurationTests, ContinueGameSavedBeforeTheUpdateIsIgnoredWithWarning)
{
	// The player updated EU5 to 1.4 but last saved under 1.3.1, and converts a 1.4 save they got from someone else.
	writeContinueGame("TestFiles/eu5documentsStale", "1.3.1", -std::chrono::hours(1));
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles/eu5documentsStale\"\n";

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, EU5Only14());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_FALSE(configuration.getEU5Version());
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] continue_game.json is older than the EU5 executable and doesn't know the current version.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] EU5 installation doesn't tell its version. We'll go by the save's.)"));
}

TEST(ConfigurationTests, ContinueGameSavedBeforeTheUpdateThrowsExceptionWhenAlreadyBeyondMaximum)
{
	// The player last saved under 1.5.0, so whatever they updated to is no older than that.
	writeContinueGame("TestFiles/eu5documentsStaleNew", "1.5.0", -std::chrono::hours(1));
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles/eu5documentsStaleNew\"\n";

	EXPECT_THROW(const auto configuration = Configuration(configurationInput, EU5Only14()), std::runtime_error);
}

TEST(ConfigurationTests, MissingEU5VersionIsNoCauseForWarnings)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "EU5DocumentsDirectory = \"TestFiles/eu5installation\"\n"; // no continue_game.json here.
	const commonItems::ConverterVersion converterVersion;

	const std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_FALSE(configuration.getEU5Version());
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([INFO] EU5 installation doesn't tell its version. We'll go by the save's.)"));
	EXPECT_THAT(log.str(), testing::Not(testing::HasSubstr("[WARNING]")));
}

TEST(ConfigurationTests, FormBlocsDefaultsToYesAndCanBeSet)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "formblocs = \"3\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	EXPECT_EQ(Configuration::FORMBLOCS::Enabled, configuration.configBlock.formBlocs);
	EXPECT_EQ(Configuration::FORMBLOCS::HREOnly, configuration2.configBlock.formBlocs);
}

TEST(ConfigurationTests, GarbageFormBlocsDefaultsWithWarnings)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput << "formblocs = \"lots\"\n";
	const commonItems::ConverterVersion converterVersion;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "formblocs = \"4\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);
	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Form blocs option lots is garbage, defaulting to forming them.)"));
	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Form blocs option 4 is unknown, defaulting to forming them.)"));
	EXPECT_EQ(Configuration::FORMBLOCS::Enabled, configuration.configBlock.formBlocs);
	EXPECT_EQ(Configuration::FORMBLOCS::Enabled, configuration2.configBlock.formBlocs);
}

TEST(ConfigurationTests, EconomyAndDownTiersDefaultToWesternizationAndYesAndCanBeSet)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "economy = \"3\"\n";
	configurationInput2 << "downtiers = \"no\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	EXPECT_EQ(Configuration::ECONOMY::CivLevel, configuration.configBlock.economy);
	EXPECT_TRUE(configuration.configBlock.downTiers);
	EXPECT_EQ(Configuration::ECONOMY::DevPopActual, configuration2.configBlock.economy);
	EXPECT_FALSE(configuration2.configBlock.downTiers);
}

TEST(ConfigurationTests, ColonialCleanupDefaultsToYesAndCanBeTurnedOffOrUpToExtreme)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "colonial_cleanup = \"no\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	std::stringstream configurationInput3;
	configurationInput3 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput3 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput3 << "colonial_cleanup = \"extreme\"\n";
	const auto configuration3 = Configuration(configurationInput3, converterVersion);

	EXPECT_EQ(Configuration::COLONIALCLEANUP::Cleanup, configuration.configBlock.colonialCleanup);
	EXPECT_EQ(Configuration::COLONIALCLEANUP::None, configuration2.configBlock.colonialCleanup);
	EXPECT_EQ(Configuration::COLONIALCLEANUP::Extreme, configuration3.configBlock.colonialCleanup);
}

TEST(ConfigurationTests, WorldConsolidationDefaultsToYesAndCanBeTurnedOff)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "world_consolidation = \"no\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	EXPECT_TRUE(configuration.configBlock.worldConsolidation);
	EXPECT_FALSE(configuration2.configBlock.worldConsolidation);
}

TEST(ConfigurationTests, RemoveTypeDefaultsToDeadCoresAndCanBeSet)
{
	std::stringstream configurationInput;
	configurationInput << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	const commonItems::ConverterVersion converterVersion;
	const auto configuration = Configuration(configurationInput, converterVersion);

	std::stringstream configurationInput2;
	configurationInput2 << "EU5Directory = \"TestFiles/eu5installation\"\n";
	configurationInput2 << "Vic3Directory = \"TestFiles/vic3installation\"\n";
	configurationInput2 << "remove_type = \"3\"\n";
	const auto configuration2 = Configuration(configurationInput2, converterVersion);

	EXPECT_EQ(Configuration::DEADCORES::DeadCores, configuration.configBlock.removeType);
	EXPECT_EQ(Configuration::DEADCORES::AllCores, configuration2.configBlock.removeType);
}

TEST(ConfigurationTests, Vic3StartsIn1836OrWhereEU5Ended)
{
	DatingData datingData;
	datingData.lastEU5Date = date("1337.4.1");

	EXPECT_EQ(date("1836.1.1"), datingData.getVic3StartDate(Configuration::STARTDATE::Vanilla));
	EXPECT_EQ(date("1337.4.1"), datingData.getVic3StartDate(Configuration::STARTDATE::Dynamic));
}
