#include "ClayManager/State/SubState.h"
#include "CountryManager/EU5Country.h"
#include "PoliticalManager/Country/Country.h"
#include "PoliticalManager/TechValues/TechValues.h"
#include "gtest/gtest.h"

namespace
{
// A landed Vic3 country over an EU5 one with this many age-weighted advances in each field.
std::shared_ptr<V3::Country> prepCountry(const double admTech,
	 const double dipTech,
	 const double milTech,
	 const double civLevel,
	 const std::string& saveData = "")
{
	std::stringstream input(saveData);
	const auto eu5Country = std::make_shared<EU5::Country>(input, 1);
	eu5Country->setTechs(admTech, dipTech, milTech);

	auto country = std::make_shared<V3::Country>();
	country->addSubState(std::make_shared<V3::SubState>());
	country->setSourceCountry(eu5Country);
	V3::ProcessedData data;
	data.civLevel = civLevel;
	country->setProcessedData(data);
	return country;
}
} // namespace

TEST(V3World_TechValuesTests, CountryIsValidFailsForLandlessCountries)
{
	V3::Country country;
	country.setSourceCountry(std::make_shared<EU5::Country>());

	EXPECT_FALSE(V3::TechValues::isValidCountryForTechConversion(country));

	country.addSubState(std::make_shared<V3::SubState>());

	EXPECT_TRUE(V3::TechValues::isValidCountryForTechConversion(country));
}

TEST(V3World_TechValuesTests, CountryIsValidFailsForSourceLessCountries)
{
	V3::Country country;
	country.addSubState(std::make_shared<V3::SubState>());

	EXPECT_FALSE(V3::TechValues::isValidCountryForTechConversion(country));

	country.setSourceCountry(std::make_shared<EU5::Country>());

	EXPECT_TRUE(V3::TechValues::isValidCountryForTechConversion(country));
}

TEST(V3World_TechValuesTests, TechValuesCanBeGeneratedAndPinged)
{
	// Administrative advances rank society, diplomatic ones production and military ones military.
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", prepCountry(1, 5, 7, 100)},
		 {"GA2", prepCountry(5, 1, 5, 100)},
		 {"GA3", prepCountry(7, 7, 1, 100)}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getSocietyTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getMilitaryTechPercentile("GA1"));

	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getSocietyTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getProductionTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getMilitaryTechPercentile("GA2"));

	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getSocietyTechPercentile("GA3"));
	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getProductionTechPercentile("GA3"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getMilitaryTechPercentile("GA3"));
}

TEST(V3World_TechValuesTests, TechValuesAreCappedByCivLevel)
{
	// Everyone knows the same, so civLevel alone decides who is first, second and third.
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", prepCountry(7, 7, 7, 100)},
		 {"GA2", prepCountry(7, 7, 7, 10)},
		 {"GA3", prepCountry(7, 7, 7, 50)}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getSocietyTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getMilitaryTechPercentile("GA1"));

	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getSocietyTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getProductionTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getMilitaryTechPercentile("GA2"));

	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getSocietyTechPercentile("GA3"));
	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getProductionTechPercentile("GA3"));
	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getMilitaryTechPercentile("GA3"));
}

TEST(V3World_TechValuesTests, WesternizedGreatPowersGetTwoTechsWorthOfAdvances)
{
	// Two techs are six advances. GA1 is five behind GA2 and jumps it. GA3 is a great power too, but not westernized, and stays last.
	const auto westernGP = prepCountry(10, 10, 10, 100, "great_power_rank = 1");
	auto data = westernGP->getProcessedData();
	data.westernized = true;
	westernGP->setProcessedData(data);
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", westernGP},
		 {"GA2", prepCountry(15, 15, 15, 100)},
		 {"GA3", prepCountry(10, 10, 10, 100, "great_power_rank = 2")}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getProductionTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getProductionTechPercentile("GA3"));
}

TEST(V3World_TechValuesTests, IdeaEffectsCountAsTechsInTheirOwnField)
{
	// A military tech from ideas is three military advances: GA1 gets ahead of GA2 in military, and nowhere else.
	const auto drilled = prepCountry(10, 10, 10, 100);
	auto data = drilled->getProcessedData();
	data.ideaEffect.mil = 1;
	drilled->setProcessedData(data);
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", drilled}, {"GA2", prepCountry(12, 12, 12, 100)}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(100, techValues.getMilitaryTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(50, techValues.getMilitaryTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(50, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(100, techValues.getProductionTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(50, techValues.getSocietyTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(100, techValues.getSocietyTechPercentile("GA2"));
}

TEST(V3World_TechValuesTests, ScorePlaceBreaksTies)
{
	// Same advances all around. The better the EU5 score place, the higher we go, and those without a place go last.
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", prepCountry(10, 10, 10, 100, "score = { score_place = 2 }")},
		 {"GA2", prepCountry(10, 10, 10, 100)},
		 {"GA3", prepCountry(10, 10, 10, 100, "score = { score_place = 1 }")}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(200.0 / 3.0, techValues.getSocietyTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(100.0 / 3.0, techValues.getSocietyTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(300.0 / 3.0, techValues.getSocietyTechPercentile("GA3"));
}

TEST(V3World_TechValuesTests, CountriesThatDontConvertTechHaveNoPercentile)
{
	const auto landless = std::make_shared<V3::Country>();
	landless->setSourceCountry(std::make_shared<EU5::Country>());
	const std::map<std::string, std::shared_ptr<V3::Country>> countries = {{"GA1", prepCountry(10, 10, 10, 100)}, {"GA2", landless}};

	const V3::TechValues techValues(countries);

	EXPECT_DOUBLE_EQ(100, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(0, techValues.getProductionTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(0, techValues.getMilitaryTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(0, techValues.getSocietyTechPercentile("GA2"));
	EXPECT_DOUBLE_EQ(0, techValues.getProductionTechPercentile("nonsense"));
}

TEST(V3World_TechValuesTests, AWorldWithoutValidCountriesIsSurvived)
{
	const V3::TechValues techValues({});

	EXPECT_DOUBLE_EQ(0, techValues.getProductionTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(0, techValues.getMilitaryTechPercentile("GA1"));
	EXPECT_DOUBLE_EQ(0, techValues.getSocietyTechPercentile("GA1"));
}
