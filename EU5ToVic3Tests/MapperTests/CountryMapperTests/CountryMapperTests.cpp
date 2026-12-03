#include "CountryManager/EU5Country.h"
#include "CountryMapper/CountryMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <stdexcept>

TEST(Mappers_CountryMapperTests, rulesCanBeLoadedInOrder)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");

	EXPECT_EQ(13, mapper.getMappingRules().size());
	const auto& rule1 = mapper.getMappingRules()[0];
	EXPECT_EQ("TA1", *rule1.getEU5Tag());
	EXPECT_EQ("GA1", *rule1.getV3Tag());
	const auto& rule12 = mapper.getMappingRules()[11];
	EXPECT_EQ("GA9", *rule12.getV3Tag());
	EXPECT_EQ("Name10", *rule12.getName());
}

TEST(Mappers_CountryMapperTests, TrivialMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA1 vic3 = GA1 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("TA1");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA1", v3Tag);
}

TEST(Mappers_CountryMapperTests, NameMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA2 name = "Name2" vic3 = GA2 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	country->setLocalizationName("english", "Name2");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA2", v3Tag);
}

TEST(Mappers_CountryMapperTests, SoloNameMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { name = "Name3" vic3 = GA3 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	country->setLocalizationName("english", "Name3");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA3", v3Tag);
}

TEST(Mappers_CountryMapperTests, SoloFlagMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { flag = flag1 vic3 = GA4 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	country->addFlag("flag1");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA4", v3Tag);
}

TEST(Mappers_CountryMapperTests, MultipleFlagMatchingMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { flag = flag1 flag = flag2 vic3 = GA4 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99");		// this is invalid/unknown TAG.
	country->addFlag("flag2"); // flag1 missing

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA4", v3Tag);
}

TEST(Mappers_CountryMapperTests, SoloReformMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { reform = reform1 vic3 = GA5 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	country->addReform("reform1");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA5", v3Tag);
}

TEST(Mappers_CountryMapperTests, MultipleReformMatchingMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { reform = reform1 reform = reform2 vic3 = GA5 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99");			 // this is invalid/unknown TAG.
	country->addReform("reform2"); // reform1 missing

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA5", v3Tag);
}

TEST(Mappers_CountryMapperTests, MixAndMatchFlagsAndReformsMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { flag = flag1 reform = reform1 vic3 = GA6 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99");			 // this is invalid/unknown TAG.
	country->addFlag("flag1");		 // will trip on GA4 example if places after GA4 line. This is normal.
	country->addReform("reform1"); // will trip on GA5 example if placed after GA5 line. This is normal.

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA6", v3Tag);
}

TEST(Mappers_CountryMapperTests, NameFlagCodeRecordMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { name = "Name7" flag_code = fc7 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	country->setLocalizationName("english", "Name7");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("X00", v3Tag);
	EXPECT_EQ("fc7", *mapper.getFlagCode("X00"));
}

TEST(Mappers_CountryMapperTests, SourceTagFlagCodeRecordMappingsWork)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA8 flag_code = fc8 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("TA8");

	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("X00", v3Tag);
	EXPECT_EQ("fc8", *mapper.getFlagCode("X00"));
}

TEST(Mappers_CountryMapperTests, ZeroMatchesAssignsTag)
{
	mappers::CountryMapper mapper;

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("D99"); // this is invalid/unknown TAG.
	const auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("X00", v3Tag);
}

TEST(Mappers_CountryMapperTests, CountryWillGetSameTagIfReprocessed)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA1 vic3 = GA1 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("TA1");
	auto v3Tag = mapper.assignV3TagToEU5Country(country);

	EXPECT_EQ("GA1", v3Tag);

	v3Tag = mapper.assignV3TagToEU5Country(country);
	EXPECT_EQ("GA1", v3Tag);
}

TEST(Mappers_CountryMapperTests, TwoCountriesWontGetSameTag)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA9 vic3 = GA9 }
	// link = { name = "Name10" vic3 = GA9 }

	const auto country1 = std::make_shared<EU5::Country>();
	country1->setTag("TA9");
	const auto country2 = std::make_shared<EU5::Country>();
	country2->setLocalizationName("english", "Name10");
	const auto v3Tag1 = mapper.assignV3TagToEU5Country(country1);
	const auto v3Tag2 = mapper.assignV3TagToEU5Country(country2); // assigned X00 since GA9 is taken.

	EXPECT_EQ("GA9", v3Tag1);
	EXPECT_EQ("X00", v3Tag2);
}

TEST(Mappers_CountryMapperTests, CountryWontGetReservedTag)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA9 vic3 = GA9 }
	// link = { name = "Name10" vic3 = GA9 } <- should get X00 but won't.
	mapper.registerKnownVanillaV3Tag("X00"); // we do this when importing vanilla and modded V3 tags

	const auto country1 = std::make_shared<EU5::Country>();
	country1->setTag("TA9");
	const auto country2 = std::make_shared<EU5::Country>();
	country2->setLocalizationName("english", "Name10");
	const auto v3Tag1 = mapper.assignV3TagToEU5Country(country1);
	const auto v3Tag2 = mapper.assignV3TagToEU5Country(country2); // assigned X00 since GA9 is taken.

	EXPECT_EQ("GA9", v3Tag1);
	EXPECT_EQ("X01", v3Tag2); // gets the next free tag.
}

TEST(Mappers_CountryMapperTests, tagIsDynamicWorksAsAdvertised)
{
	const mappers::CountryMapper mapper;
	EXPECT_TRUE(mapper.tagIsDynamic("C01"));
	EXPECT_FALSE(mapper.tagIsDynamic("CC1"));
	EXPECT_FALSE(mapper.tagIsDynamic("CCC"));
	EXPECT_FALSE(mapper.tagIsDynamic("0C0"));
	EXPECT_FALSE(mapper.tagIsDynamic("0CC"));
	EXPECT_FALSE(mapper.tagIsDynamic("00C"));
}

TEST(Mappers_CountryMapperTests, tagIsNonCanonWorksAsAdvertised)
{
	const mappers::CountryMapper mapper;
	EXPECT_TRUE(mapper.tagIsNonCanon("C01"));
	EXPECT_TRUE(mapper.tagIsNonCanon("C0C"));
	EXPECT_FALSE(mapper.tagIsNonCanon("CC1"));
	EXPECT_FALSE(mapper.tagIsNonCanon("CCC"));
	EXPECT_FALSE(mapper.tagIsNonCanon("0C0"));
	EXPECT_FALSE(mapper.tagIsNonCanon("0CC"));
	EXPECT_FALSE(mapper.tagIsNonCanon("00C"));
}

TEST(Mappers_CountryMapperTests, nonAsciiTagsAreNeitherDynamicNorNonCanon)
{
	const mappers::CountryMapper mapper;
	const std::string utf8Tag =
		 "\xC3\x89"
		 "0A"; // Some mod's idea of a tag, with an E-acute up front.
	EXPECT_FALSE(mapper.tagIsDynamic(utf8Tag));
	EXPECT_FALSE(mapper.tagIsNonCanon(utf8Tag));
}

TEST(Mappers_CountryMapperTests, tagsCanBeRelinked)
{
	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	// link = { eu5 = TA8 flag_code = fc8 }

	const auto country = std::make_shared<EU5::Country>();
	country->setTag("TA8");
	const auto v3Tag = mapper.assignV3TagToEU5Country(country);
	mapper.relink("TA8", v3Tag, "NEW");

	EXPECT_EQ("NEW", *mapper.getV3Tag("TA8"));
	EXPECT_EQ("TA8", *mapper.getEU5Tag("NEW"));
	EXPECT_FALSE(mapper.getEU5Tag(v3Tag));
	EXPECT_EQ("fc8", *mapper.getFlagCode("NEW")); // flag code tags along.
	EXPECT_FALSE(mapper.getFlagCode(v3Tag));
}

TEST(Mappers_CountryMapperTests, newTagCanBeRequested)
{
	mappers::CountryMapper mapper;

	auto tag = mapper.requestNewV3Tag();
	EXPECT_EQ("X00", tag);
	tag = mapper.requestNewV3Tag();
	EXPECT_EQ("X01", tag);
	tag = mapper.requestNewV3Tag();
	EXPECT_EQ("X02", tag);
}

TEST(Mappers_CountryMapperTests, tagGeneratorMovesOnToLettersAfterDigits)
{
	mappers::CountryMapper mapper;

	std::string tag;
	for (auto index = 0; index < ('X' - 'A' + 1) * 100; ++index)
		tag = mapper.requestNewV3Tag();
	EXPECT_EQ("A99", tag); // two digits are done.

	EXPECT_EQ("X0A", mapper.requestNewV3Tag()); // so on with a digit and a letter.
	EXPECT_EQ("X0B", mapper.requestNewV3Tag());
	EXPECT_TRUE(mapper.tagIsNonCanon("X0B"));
}

TEST(Mappers_CountryMapperTests, tagGeneratorThrowsAfterExhaustingValidPrefixes)
{
	mappers::CountryMapper mapper;

	std::string tag;
	for (auto index = 0; index < ('X' - 'A' + 1) * (100 + 260); ++index)
		tag = mapper.requestNewV3Tag();

	EXPECT_EQ("A9Z", tag);
	EXPECT_THROW(
		 {
			 const auto exhaustedTag = mapper.requestNewV3Tag();
			 static_cast<void>(exhaustedTag);
		 },
		 std::runtime_error);
}

TEST(Mappers_CountryMapperTests, tagGeneratorWillSkipCollisions)
{
	const auto country1 = std::make_shared<EU5::Country>();
	country1->setTag("Y00"); // will map to X01

	mappers::CountryMapper mapper;
	mapper.loadMappingRules("TestFiles/configurables/country_mappings.txt");
	auto tag = mapper.assignV3TagToEU5Country(country1);
	EXPECT_EQ("X01", tag);

	tag = mapper.requestNewV3Tag();
	EXPECT_EQ("X00", tag);
	tag = mapper.requestNewV3Tag();
	EXPECT_EQ("X02", tag);
}

TEST(Mappers_CountryMapperTests, relinkingUnknownTagComplainsAndDoesNothing)
{
	mappers::CountryMapper mapper;

	std::stringstream log;
	std::streambuf* cout_buffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());

	mapper.relink("NON", "X00", "X01");

	std::cout.rdbuf(cout_buffer);

	EXPECT_THAT(log.str(), testing::HasSubstr(R"([WARNING] Relinking eu5 tag NON failed, it was never linked!)"));
	EXPECT_FALSE(mapper.getV3Tag("NON"));
	EXPECT_FALSE(mapper.getEU5Tag("X01"));
}

TEST(Mappers_CountryMapperTests, tagGeneratorSkipsReservedTags)
{
	mappers::CountryMapper mapper;
	mapper.registerReservedV3Tag("X00"); // Decentralized World holds this one.
	mapper.registerReservedV3Tag("X01");

	EXPECT_TRUE(mapper.tagIsReserved("X00"));
	EXPECT_FALSE(mapper.tagIsReserved("X02"));
	EXPECT_EQ("X02", mapper.requestNewV3Tag());
}

TEST(Mappers_CountryMapperTests, rulesPointingAtReservedTagsGenerateANewTag)
{
	std::stringstream input;
	input << "link = { eu5 = SWE vic3 = Z01 } # some DW tag nobody should take\n";
	input << "link = { eu5 = DAN vic3 = DEN }\n";
	mappers::CountryMapper mapper;
	mapper.loadMappingRules(input);
	mapper.registerReservedV3Tag("Z01");

	const auto swe = std::make_shared<EU5::Country>("SWE", 1);
	const auto dan = std::make_shared<EU5::Country>("DAN", 2);

	std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const auto sweTag = mapper.assignV3TagToEU5Country(swe);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("X00", sweTag);
	EXPECT_EQ("DEN", mapper.assignV3TagToEU5Country(dan));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Country mapping for SWE points to reserved tag Z01. Generating a new one."));
}

TEST(Mappers_CountryMapperTests, unmappedEU5TagsNeverLandOnKnownVanillaTags)
{
	mappers::CountryMapper mapper;
	mapper.registerKnownVanillaV3Tag("X00"); // vanilla knows these, even if nobody converts them.
	mapper.registerKnownVanillaV3Tag("X01");

	const auto country = std::make_shared<EU5::Country>("NEW", 1); // a new EU5 tag, no rules for it.

	EXPECT_EQ("X02", mapper.assignV3TagToEU5Country(country));
	EXPECT_EQ("X02", mapper.assignV3TagToEU5Country(country)); // and asking again changes nothing.
}
