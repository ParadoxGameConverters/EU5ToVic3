#include "CommonFunctions.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
}

TEST(EU5World_DefaultMapParserTests, parserDefaultsToEmpty)
{
	const EU5::DefaultMapParser parser;

	EXPECT_TRUE(parser.getSeas().empty());
	EXPECT_TRUE(parser.getLakes().empty());
	EXPECT_TRUE(parser.getImpassables().empty());
	EXPECT_TRUE(parser.getNonOwnables().empty());
	EXPECT_TRUE(parser.getPorts().empty());
	EXPECT_EQ("ports.csv", parser.getPortsFileName());
	EXPECT_TRUE(parser.getCrossings().empty());
	EXPECT_EQ("adjacencies.csv", parser.getAdjacenciesFileName());
}

TEST(EU5World_DefaultMapParserTests, defaultMapCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "provinces = \"locations.png\"\n";
	input << "ports = \"my_ports.csv\"\n";
	input << "adjacencies = \"my_adjacencies.csv\"\n";
	input << "equator_y = 3340\n";
	input << "sound_toll = { oresund = helsingor }\n";
	input << "volcanoes = { klikitat #Mount St. Helens\n";
	input << "}\n";
	input << "sea_zones = {\n";
	input << "\t# Baltic Sea\n";
	input << "\tstockholms_skargard tralhavet\n";
	input << "}\n";
	input << "sea_zones = { alands_hav }\n"; // repeated lists add up.
	input << "lakes = { malaren hjalmaren_lake }\n";
	input << "impassable_mountains = { s_jamtland_wasteland }\n";
	input << "non_ownable = { timimoun_qulaia_corridor sahel_corridor01 }\n";
	EU5::DefaultMapParser parser;
	parser.loadDefaultMap(input);

	EXPECT_THAT(parser.getSeas(), testing::UnorderedElementsAre("stockholms_skargard", "tralhavet", "alands_hav"));
	EXPECT_THAT(parser.getLakes(), testing::UnorderedElementsAre("malaren", "hjalmaren_lake"));
	EXPECT_THAT(parser.getImpassables(), testing::UnorderedElementsAre("s_jamtland_wasteland"));
	EXPECT_THAT(parser.getNonOwnables(), testing::UnorderedElementsAre("timimoun_qulaia_corridor", "sahel_corridor01"));
	EXPECT_EQ("my_ports.csv", parser.getPortsFileName());
	EXPECT_EQ("my_adjacencies.csv", parser.getAdjacenciesFileName());

	EXPECT_TRUE(parser.isSea("tralhavet"));
	EXPECT_FALSE(parser.isSea("malaren"));
	EXPECT_TRUE(parser.isLake("malaren"));
	EXPECT_TRUE(parser.isImpassable("s_jamtland_wasteland"));
	EXPECT_TRUE(parser.isNonOwnable("sahel_corridor01"));
	EXPECT_FALSE(parser.isNonOwnable("stockholm"));
}

TEST(EU5World_DefaultMapParserTests, weirdMapFileNamesAreIgnored)
{
	std::stringstream input;
	input << "ports = \"../../../somewhere/else.csv\"\n";
	input << "adjacencies = \"\"\n";
	EU5::DefaultMapParser parser;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	parser.loadDefaultMap(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ("ports.csv", parser.getPortsFileName());
	EXPECT_EQ("adjacencies.csv", parser.getAdjacenciesFileName());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] default.map points to a weird map file (../../../somewhere/else.csv). Sticking with ports.csv."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] default.map points to a weird map file (). Sticking with adjacencies.csv."));
}

TEST(EU5World_DefaultMapParserTests, portsCanBeLoaded)
{
	std::stringstream input;
	input << "LandProvince;SeaZone;x;y;\n";
	input << "stockholm;stockholms_skargard;8532;6945;x\r\n"; // windows line endings are fine.
	input << "norrtalje;tralhavet;8554;6980;x\n";
	input << "stockholm;alands_hav;8540;6950;x\n";
	EU5::DefaultMapParser parser;
	parser.loadPorts(input);

	EXPECT_EQ(2, parser.getPorts().size());
	EXPECT_THAT(parser.getPorts().at("stockholm"), testing::UnorderedElementsAre("stockholms_skargard", "alands_hav"));
	EXPECT_TRUE(parser.isCoastal("norrtalje"));
	EXPECT_FALSE(parser.isCoastal("uppsala"));
}

TEST(EU5World_DefaultMapParserTests, portsFileWithBOMLoadsItsPortsAndNothingElse)
{
	std::stringstream input;
	input << commonItems::utf8BOM << "LandProvince;SeaZone;x;y;\n";
	input << "stockholm;stockholms_skargard;8532;6945;x\n";
	EU5::DefaultMapParser parser;
	parser.loadPorts(input);

	EXPECT_EQ(1, parser.getPorts().size()); // the header is still a header.
	EXPECT_TRUE(parser.isCoastal("stockholm"));
}

TEST(EU5World_DefaultMapParserTests, brokenPortLinesAreSkippedWithWarnings)
{
	std::stringstream input;
	input << ";broken;1;2;x\n";
	input << "this is garbage\n";
	input << "lonely_location\n";
	input << "\n";
	input << "# norrtalje;tralhavet;8554;6980;x\n";
	input << "stockholm;stockholms_skargard;8532;6945;x\n";
	EU5::DefaultMapParser parser;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	parser.loadPorts(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_EQ(1, parser.getPorts().size());
	EXPECT_TRUE(parser.isCoastal("stockholm"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in ports file: ;broken;1;2;x"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in ports file: this is garbage"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in ports file: lonely_location"));
}

TEST(EU5World_DefaultMapParserTests, defaultMapAndPortsCanBeLoadedFromInstallation)
{
	EU5::DefaultMapParser parser;
	parser.loadDefaultMap(modFS);

	EXPECT_THAT(parser.getSeas(), testing::UnorderedElementsAre("stockholms_skargard", "tralhavet", "alands_hav"));
	EXPECT_THAT(parser.getLakes(), testing::UnorderedElementsAre("malaren", "hjalmaren_lake"));
	EXPECT_THAT(parser.getImpassables(), testing::UnorderedElementsAre("s_jamtland_wasteland"));
	EXPECT_THAT(parser.getNonOwnables(), testing::UnorderedElementsAre("timimoun_qulaia_corridor"));
	EXPECT_EQ(2, parser.getPorts().size());
	EXPECT_TRUE(parser.isCoastal("stockholm"));
	EXPECT_TRUE(parser.isCoastal("norrtalje"));
	EXPECT_THAT(parser.getCrossings(),
		 testing::UnorderedElementsAre(testing::Pair("messina", testing::UnorderedElementsAre("reggiocal")),
			  testing::Pair("reggiocal", testing::UnorderedElementsAre("messina"))));
}

TEST(EU5World_DefaultMapParserTests, missingDefaultMapThrowsException)
{
	const auto emptyFS = commonItems::ModFilesystem("TestFiles/nonexistent_installation", {});
	EU5::DefaultMapParser parser;

	EXPECT_THROW(parser.loadDefaultMap(emptyFS), std::runtime_error);
}

TEST(EU5World_DefaultMapParserTests, seaCrossingsGoBothWays)
{
	std::stringstream input;
	input << commonItems::utf8BOM << "From;To;Type;Through;start_x;start_y;stop_x;stop_y;Comment\n";
	input << "messina;reggiocal;sea;strait_messina;8396;5518;8404;5519;xxx\r\n"; // windows line endings are fine.
	input << "pag;kaseg;sea;kvarner_gulf;8372;5925;8375;5927;xxx\n";
	input << "pag;senj;sea;kvarner_gulf;8366;5938;8370;5938;xxx\n";
	EU5::DefaultMapParser parser;
	parser.loadCrossings(input);

	EXPECT_EQ(5, parser.getCrossings().size()); // the header is still a header.
	EXPECT_THAT(parser.getCrossings().at("messina"), testing::UnorderedElementsAre("reggiocal"));
	EXPECT_THAT(parser.getCrossings().at("reggiocal"), testing::UnorderedElementsAre("messina"));
	EXPECT_THAT(parser.getCrossings().at("pag"), testing::UnorderedElementsAre("kaseg", "senj"));
	EXPECT_THAT(parser.getCrossings().at("kaseg"), testing::UnorderedElementsAre("pag"));
	EXPECT_THAT(parser.getCrossings().at("senj"), testing::UnorderedElementsAre("pag"));
}

TEST(EU5World_DefaultMapParserTests, canalsAreNotCrossings)
{
	std::stringstream input;
	input << "bardawil_coast;gulf_suez;canal;suez;9168;5106;9173;5029;Suez Canal - TBD pixel coords from map team\n";
	input << "limon_bay;panama_gulf;canal;panama;4074;3878;4070;3839;Panama Canal - TBD pixel coords from map team\n";
	EU5::DefaultMapParser parser;
	parser.loadCrossings(input);

	EXPECT_TRUE(parser.getCrossings().empty());
}

TEST(EU5World_DefaultMapParserTests, brokenCrossingLinesAreSkippedWithWarnings)
{
	std::stringstream input;
	input << ";reggiocal;sea;strait_messina;8396;5518;8404;5519;xxx\n";
	input << "messina;reggiocal\n";
	input << "this is garbage;reggiocal;sea\n";
	input << "\n";
	input << "# pag;senj;sea;kvarner_gulf;8366;5938;8370;5938;xxx\n";
	input << "krk;crikvenica;sea;kvarner_gulf;8359;5959;8363;5964;xxx\n";
	EU5::DefaultMapParser parser;

	std::stringstream log;
	auto* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	parser.loadCrossings(input);
	std::cout.rdbuf(coutBuffer);

	EXPECT_THAT(parser.getCrossings(),
		 testing::UnorderedElementsAre(testing::Pair("krk", testing::UnorderedElementsAre("crikvenica")),
			  testing::Pair("crikvenica", testing::UnorderedElementsAre("krk"))));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in adjacencies file: ;reggiocal;sea;strait_messina;8396;5518;8404;5519;xxx"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in adjacencies file: messina;reggiocal"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Broken line in adjacencies file: this is garbage;reggiocal;sea"));
}
